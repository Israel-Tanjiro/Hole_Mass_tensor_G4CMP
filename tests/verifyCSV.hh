// verifyCSV.hh: provenance header for verification CSV files
//
// Writes, before the single column-header line (with units):
//   # <ID>: <description>
//   # commit <hash from $G4CMP_COMMIT, else 'unknown'>
//   # geant4 <version from G4VERSION_NUMBER>
//   # seed <CLHEP seed at the time of the call>
//
// The commit is passed in by the run script (git rev-parse --short HEAD),
// since the test binary does not know it.
//
// 20261202  I. Hernandez

#ifndef verifyCSV_hh
#define verifyCSV_hh 1

#include "G4Version.hh"
#include "Randomize.hh"
#include <cstdlib>
#include <fstream>
#include <string>

namespace verifyCSV {
  inline std::string geant4Version() {
    const int v = G4VERSION_NUMBER;		// e.g. 1074, 1132
    return std::to_string(v/100) + "." + std::to_string((v/10)%10) + "."
      + std::to_string(v%10);
  }

  inline void header(std::ofstream& out, const std::string& id,
		     const std::string& description,
		     const std::string& columns) {
    const char* commit = std::getenv("G4CMP_COMMIT");
    out << "# " << id << ": " << description << "\n"
	<< "# commit " << (commit ? commit : "unknown") << "\n"
	<< "# geant4 " << geant4Version() << "\n"
	<< "# seed " << CLHEP::HepRandom::getTheSeed() << "\n"
	<< columns << "\n";
  }

  // Output path <dir>/<id>.csv, or <dir>/<id>_g4-<version>.csv when
  // $G4CMP_VERIFY_SUFFIX is set (second Geant4 version)
  inline std::string path(const std::string& dir, const std::string& id) {
    const char* suf = std::getenv("G4CMP_VERIFY_SUFFIX");
    return dir + "/" + id + (suf ? std::string("_g4-") + geant4Version() : "")
      + ".csv";
  }
}

#endif	/* verifyCSV_hh */
