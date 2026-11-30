#pragma once
#ifndef CATA_SRC_COOP_TRACE_H
#define CATA_SRC_COOP_TRACE_H

// Co-op diagnostics (P1-6c follow-up): a timestamped event trace for
// measuring the input -> host -> simulation -> client -> screen pipeline,
// the shared pause and monster synchronization.
//
// Off unless the environment variable CATA_COOP_TRACE names a file. Each line
// is "<monotonic ns> <event> <values...>"; use one file per process. The clock is shared
// by all processes on one computer, so a host's and a client's traces can be
// merged and compared directly. tools/coop_client/trace_report.py summarises
// a pair of traces.

#include <cstdint>

namespace coop_trace
{

bool enabled();
// Writes one event line (values that are not needed are left 0).
void mark( const char *event, int64_t a = 0, int64_t b = 0, int64_t c = 0, int64_t d = 0,
           int64_t e = 0 );

} // namespace coop_trace

#endif // CATA_SRC_COOP_TRACE_H
