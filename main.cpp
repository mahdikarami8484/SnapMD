/* 

SNAP MD

Facilitating the Management of Molecular Dynamics Simulation Runs

*/
#include "hardware_config.h"
#include "workspace_manager.h"
#include "executor.h"


int main() {
    HardwareConfig hc = HardwareConfig("~/lammps_src/build/lmp", ComputeBackend::GPU, 4, 1);
    std::cout << hc.buildExecutionCommand("./meow") << std::endl;
    WorkspaceManager wm = WorkspaceManager("/mnt/d/My Books/Articles/Argon MD");
    wm.initialize();
    RunInfo runInfo = wm.createRunSnapshot("in.argon_poiseuille", {});
    Executor ex;
    ex.executeRun(hc, runInfo);
    return 0; 
}