// The signals of the scope, in the order in which they go to the editor
#pragma once

namespace monique_sync
{
enum ScopeSignal
{
    masterOsc, masterSwitch, osc2, osc3,
    filter1Left, filter2Left, filter3Left,
    filter1Right, filter2Right, filter3Right,
    filterEnv1, filterEnv2, filterEnv3,
    eq, outLeft, outRight, outEnv,
    numSignals
};
}
