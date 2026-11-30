#include "coop_trace.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>

namespace coop_trace
{

namespace
{

struct trace_file {
    bool tried = false;
    std::FILE *f = nullptr;
};

trace_file &file()
{
    static trace_file t;
    if( !t.tried ) {
        t.tried = true;
        if( const char *path = std::getenv( "CATA_COOP_TRACE" ) ) {
            t.f = std::fopen( path, "a" );
        }
    }
    return t;
}

} // namespace

bool enabled()
{
    return file().f != nullptr;
}

void mark( const char *event, int64_t a, int64_t b, int64_t c, int64_t d, int64_t e )
{
    std::FILE *f = file().f;
    if( f == nullptr ) {
        return;
    }
    const long long ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
                             std::chrono::steady_clock::now().time_since_epoch() ).count();
    std::fprintf( f, "%lld %s %lld %lld %lld %lld %lld\n", ns, event, static_cast<long long>( a ),
                  static_cast<long long>( b ), static_cast<long long>( c ),
                  static_cast<long long>( d ), static_cast<long long>( e ) );
    std::fflush( f );
}

} // namespace coop_trace
