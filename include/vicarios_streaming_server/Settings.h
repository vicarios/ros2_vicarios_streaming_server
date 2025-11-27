#pragma once

// set to zero in order to use older sync server
#define USE_ASYNC 1

// enabling depth was causing the RS to stream slower video filteredCloud
// this might be fixable, but for now we can keep this define here
#define RS_WITH_DEPTH 0
