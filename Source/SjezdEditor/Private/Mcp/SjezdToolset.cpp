#include "Mcp/SjezdToolset.h"

#include "SjezdSim/Piste.h"
#include "SjezdSim/Spec.gen.h"
#include "SjezdSim/Trough.h"

FString USjezdToolset::GetSpec()
{
	const sjezd::Piste Piste;
	const sjezd::Trough Trough;
	return FString::Printf(TEXT("{\"spec_id\":\"%s\",\"track_m\":{\"cerna_stena\":%.1f,\"kotlina\":%.1f}}"),
		ANSI_TO_TCHAR(sjezd::SPEC_ID), Piste.frame.length(), Trough.frame.length());
}
