// src/plot_generator.cpp
#include "plot_generator.h"
#include "logger.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {

std::string pythonString(const std::string& value) {
    std::ostringstream escaped;
    escaped << '"';
    for (unsigned char c : value) {
        switch (c) {
        case '\\': escaped << "\\\\"; break;
        case '"': escaped << "\\\""; break;
        case '\n': escaped << "\\n"; break;
        case '\r': escaped << "\\r"; break;
        case '\t': escaped << "\\t"; break;
        default:
            if (c < 0x20) {
                escaped << "\\x" << std::hex << std::setw(2) << std::setfill('0')
                        << static_cast<int>(c) << std::dec;
            } else {
                escaped << static_cast<char>(c);
            }
        }
    }
    escaped << '"';
    return escaped.str();
}

std::string timeUnitFor(const std::string& units) {
    if (units == "real")  return "fs";
    if (units == "metal") return "ps";
    if (units == "si")    return "s";
    return "tau (lj)";
}

std::string writeAveChunkScript(const fs::path& scriptPath,
                                const fs::path& runDir,
                                const LammpsOutputSpec& spec) {
    std::ofstream out(scriptPath);
    out << "from pathlib import Path\n"
        << "import numpy as np\n"
        << "import matplotlib.pyplot as plt\n\n"
        << "run_dir = Path(r\"" << runDir.string() << "\")\n"
        << "data_file = run_dir / r\"" << spec.filePath << "\"\n"
        << "out_png = Path(__file__).with_suffix(\".png\")\n\n"
        << "blocks = []\n"
        << "current_rows = []\n"
        << "expected_chunks = 0\n\n"
        << "with data_file.open(\"r\", encoding=\"utf-8\", errors=\"ignore\") as f:\n"
        << "    for line in f:\n"
        << "        s = line.strip()\n"
        << "        if not s or s.startswith(\"#\"):\n"
        << "            continue\n"
        << "        parts = s.split()\n"
        << "        if expected_chunks == 0 and len(parts) >= 2:\n"
        << "            try:\n"
        << "                _step = int(parts[0])\n"
        << "                nchunks = int(parts[1])\n"
        << "                if nchunks > 0:\n"
        << "                    expected_chunks = nchunks\n"
        << "                    current_rows = []\n"
        << "            except ValueError:\n"
        << "                pass\n"
        << "            continue\n"
        << "        if expected_chunks > 0:\n"
        << "            try:\n"
        << "                current_rows.append([float(x) for x in parts])\n"
        << "            except ValueError:\n"
        << "                continue\n"
        << "            if len(current_rows) == expected_chunks:\n"
        << "                blocks.append(np.array(current_rows, dtype=float))\n"
        << "                expected_chunks = 0\n"
        << "                current_rows = []\n\n"
        << "if not blocks:\n"
        << "    raise RuntimeError(f\"No complete ave/chunk blocks found in {data_file}\")\n\n"
        << "arr = blocks[-1]\n"
        << "coord = arr[:, 1]\n"
        << "plt.figure(figsize=(8, 4.5))\n"
        << "for col in range(3, arr.shape[1]):\n"
        << "    plt.plot(coord, arr[:, col], marker=\"o\", markersize=3, label=f\"col_{col}\")\n"
        << "plt.xlabel(f\"Chunk Coordinate (units: " << spec.units << ")\")\n"
        << "plt.ylabel(f\"Profile Value (units: " << spec.units << ")\")\n"
        << "plt.title(\"" << spec.id << " - " << spec.filePath << "\")\n"
        << "plt.grid(True, alpha=0.3)\n"
        << "plt.legend()\n"
        << "plt.tight_layout()\n"
        << "plt.savefig(out_png, dpi=180)\n"
        << "print(f\"Saved {out_png}\")\n";
    return scriptPath.string();
}

std::string writeAveTimeScript(const fs::path& scriptPath,
                               const fs::path& runDir,
                               const LammpsOutputSpec& spec) {
    std::ofstream out(scriptPath);
    if (!out) {
        throw std::runtime_error("Failed to create plot script: " + scriptPath.string());
    }
    out << "from pathlib import Path\n"
        << "import numpy as np\n"
        << "import matplotlib.pyplot as plt\n\n"
        << "run_dir = Path(" << pythonString(runDir.string()) << ")\n"
        << "data_file = run_dir / " << pythonString(spec.filePath) << "\n"
        << "out_png = Path(__file__).with_suffix(\".png\")\n\n"
        << "rows = []\n"
        << "with data_file.open(\"r\", encoding=\"utf-8\", errors=\"ignore\") as f:\n"
        << "    for line in f:\n"
        << "        s = line.strip()\n"
        << "        if not s or s.startswith(\"#\"):\n"
        << "            continue\n"
        << "        parts = s.split()\n"
        << "        if len(parts) >= 2:\n"
        << "            try:\n"
        << "                rows.append([float(x) for x in parts])\n"
        << "            except ValueError:\n"
        << "                pass\n\n"
        << "if not rows:\n"
        << "    raise RuntimeError(f\"No numeric rows in {data_file}\")\n\n"
        << "arr = np.array(rows)\n"
        << "x = arr[:, 0]\n"
        << "plt.figure(figsize=(8, 4.5))\n"
        << "for col in range(1, arr.shape[1]):\n"
        << "    plt.plot(x, arr[:, col], label=f\"col_{col}\")\n"
        << "plt.xlabel(" << pythonString("Step / Time (" + timeUnitFor(spec.units) + ")") << ")\n"
        << "plt.ylabel(" << pythonString("Value (units: " + spec.units + ")") << ")\n"
        << "plt.title(" << pythonString(spec.id + " - " + spec.filePath) << ")\n"
        << "plt.legend()\n"
        << "plt.tight_layout()\n"
        << "plt.savefig(out_png, dpi=180)\n"
        << "print(f\"Saved {out_png}\")\n";
    if (!out.good()) {
        throw std::runtime_error("Failed while writing plot script: " + scriptPath.string());
    }
    return scriptPath.string();
}

std::string writeGenericNoteScript(const fs::path& scriptPath,
                                   const fs::path& runDir,
                                   const LammpsOutputSpec& spec) {
    std::ofstream out(scriptPath);
    if (!out) {
        throw std::runtime_error("Failed to create plot script: " + scriptPath.string());
    }
    out << "from pathlib import Path\n"
        << "run_dir = Path(" << pythonString(runDir.string()) << ")\n"
        << "target = run_dir / " << pythonString(spec.filePath) << "\n"
        << "print(\"[\" + " << pythonString(spec.id) << " + \"] units=\" + "
        << pythonString(spec.units)
        << " + f\" exists={target.exists()} path={target}\")\n";
    if (!out.good()) {
        throw std::runtime_error("Failed while writing plot script: " + scriptPath.string());
    }
    return scriptPath.string();
}

} // namespace

std::vector<fs::path> PlotGenerator::generateScripts(
    const fs::path& runDir,
    const std::vector<LammpsOutputSpec>& specs) {

    fs::path plotsDir = runDir / "plots";
    std::error_code ec;
    fs::create_directories(plotsDir, ec);
    if (ec) {
        throw std::runtime_error("Failed to create plots directory '" + plotsDir.string() +
                                 "': " + ec.message());
    }

    std::vector<fs::path> generated;
    int idx = 0;
    for (const auto& spec : specs) {
        ++idx;
        std::ostringstream name;
        name << "plot_" << std::setw(2) << std::setfill('0') << idx
             << "_" << spec.id << ".py";
        fs::path scriptPath = plotsDir / name.str();

        if (spec.kind == OutputKind::AveTime) {
            writeAveTimeScript(scriptPath, runDir, spec);
        } else if (spec.kind == OutputKind::AveChunk) {
            writeAveChunkScript(scriptPath, runDir, spec);
        } else {
            writeGenericNoteScript(scriptPath, runDir, spec);
        }
        generated.push_back(scriptPath);
    }

    Logger::info("Generated " + std::to_string(generated.size()) +
                 " plot scripts in " + plotsDir.string());
    return generated;
}