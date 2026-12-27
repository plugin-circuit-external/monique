// MTS-ESP shares the tuning through memory of the computer that a web module can't reach: there is never a master.
#pragma once

struct MTSClient;

inline MTSClient* MTS_RegisterClient() { return nullptr; }
inline void MTS_DeregisterClient (MTSClient*) {}
inline bool MTS_HasMaster (MTSClient*) { return false; }
inline double MTS_RetuningInSemitones (MTSClient*, char, char) { return 0.0; }
