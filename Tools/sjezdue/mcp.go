package main

import (
	"bufio"
	"bytes"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"os"
	"strings"
	"time"
)

type rpcReply struct {
	ID     *int
	Result json.RawMessage
	Error  *struct {
		Code    int
		Message string
	}
}

// mcpClient is a minimal MCP client over Streamable HTTP, the fallback of plan ch. 5.3. One call at a time.
type mcpClient struct {
	url, session, protocol string
	id                     int
	http                   http.Client
}

func (c *mcpClient) post(method string, params any, notify bool) (json.RawMessage, error) {
	msg := map[string]any{"jsonrpc": "2.0", "method": method}
	if params != nil {
		msg["params"] = params
	}
	if !notify {
		c.id++
		msg["id"] = c.id
	}
	body, err := json.Marshal(msg)
	if err != nil {
		return nil, err
	}
	req, err := http.NewRequest(http.MethodPost, c.url, bytes.NewReader(body))
	if err != nil {
		return nil, err
	}
	req.Header.Set("Content-Type", "application/json")
	req.Header.Set("Accept", "application/json, text/event-stream")
	if c.session != "" {
		req.Header.Set("Mcp-Session-Id", c.session)
	}
	if c.protocol != "" {
		req.Header.Set("MCP-Protocol-Version", c.protocol)
	}
	res, err := c.http.Do(req)
	if err != nil {
		return nil, err
	}
	defer res.Body.Close()
	if s := res.Header.Get("Mcp-Session-Id"); s != "" {
		c.session = s
	}
	if res.StatusCode >= 300 {
		text, _ := io.ReadAll(io.LimitReader(res.Body, 2000))
		return nil, fmt.Errorf("%s: %s %s", method, res.Status, text)
	}
	if notify {
		return nil, nil
	}
	if !strings.HasPrefix(res.Header.Get("Content-Type"), "text/event-stream") {
		data, err := io.ReadAll(res.Body)
		if err != nil {
			return nil, err
		}
		result, _, err := c.reply(data)
		return result, err
	}
	lines := bufio.NewReader(res.Body) // not a Scanner: a picture is one very long line
	for {
		line, err := lines.ReadString('\n')
		if data, ok := strings.CutPrefix(line, "data:"); ok && strings.TrimSpace(data) != "" {
			if result, mine, err := c.reply([]byte(data)); mine || err != nil {
				return result, err
			}
		}
		if err != nil {
			return nil, fmt.Errorf("%s: stream ended without a reply: %w", method, err)
		}
	}
}

func (c *mcpClient) reply(data []byte) (result json.RawMessage, mine bool, err error) {
	var r rpcReply
	if err := json.Unmarshal(data, &r); err != nil {
		return nil, false, err
	}
	if r.ID == nil || *r.ID != c.id {
		return nil, false, nil
	}
	if r.Error != nil {
		return nil, true, fmt.Errorf("MCP error %d: %s", r.Error.Code, r.Error.Message)
	}
	return r.Result, true, nil
}

func mcpConnect() (*mcpClient, error) {
	data, err := os.ReadFile(".mcp.json")
	if err != nil {
		return nil, err
	}
	var cfg struct {
		McpServers map[string]struct{ URL string }
	}
	if err := json.Unmarshal(data, &cfg); err != nil {
		return nil, err
	}
	c := &mcpClient{url: cfg.McpServers["unreal-mcp"].URL, http: http.Client{Timeout: 60 * time.Second}}
	res, err := c.post("initialize", map[string]any{"protocolVersion": "2025-06-18", "capabilities": map[string]any{},
		"clientInfo": map[string]any{"name": "sjezdue", "version": "1"}}, false)
	if err != nil {
		return nil, fmt.Errorf("is the editor running (ue editor)? %w", err)
	}
	var init struct{ ProtocolVersion string }
	if err := json.Unmarshal(res, &init); err != nil {
		return nil, err
	}
	c.protocol = init.ProtocolVersion
	_, err = c.post("notifications/initialized", nil, true)
	return c, err
}

func mcp(sub string, args []string) error {
	call := sub == "call" && (len(args) == 1 || len(args) == 2)
	if sub != "tools" && !call {
		return errors.New("usage: mcp tools | call <tool> [json]")
	}
	c, err := mcpConnect()
	if err != nil {
		return err
	}
	if !call {
		res, err := c.post("tools/list", map[string]any{}, false)
		if err != nil {
			return err
		}
		fmt.Println(string(res))
		return nil
	}
	input := json.RawMessage("{}")
	if len(args) == 2 {
		input = json.RawMessage(args[1])
	}
	if !json.Valid(input) {
		return errors.New("the tool input is not valid JSON")
	}
	res, err := c.post("tools/call", map[string]any{"name": args[0], "arguments": input}, false)
	if err != nil {
		return err
	}
	var out struct {
		IsError bool
		Content []struct {
			Type, Text, MimeType string
			Data                 []byte
		}
	}
	if err := json.Unmarshal(res, &out); err != nil {
		return err
	}
	for i, part := range out.Content {
		if part.Type == "text" {
			fmt.Println(part.Text)
			continue
		}
		file := fmt.Sprintf("run/mcp-%d.%s", i, part.MimeType[strings.LastIndex(part.MimeType, "/")+1:])
		if err := os.WriteFile(file, part.Data, 0o644); err != nil {
			return err
		}
		fmt.Println("saved", file)
	}
	if out.IsError {
		return errors.New("the tool reported an error")
	}
	return nil
}
