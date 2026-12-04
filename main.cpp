#include <iostream>
#include <stdexcept>
#include <string>

#include "DataLoader.h"
#include "Simulation.h"
#include "Visualizer.h"

// Loads the CSV data, opens the visualizer, and reports B-Tree statistics on exit.
int main(int argc, char* argv[]) {
    std::string patientsPath = "patients.csv";
    std::string doctorsPath = "doctors.csv";
    std::string fontPath = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    int degree = 3;

    try {
        if (argc >= 3) {
            patientsPath = argv[1];
            doctorsPath = argv[2];
        }
        if (argc >= 4) {
            degree = std::stoi(argv[3]);
            if (degree < 2) {
                throw std::invalid_argument("B-Tree minimum degree must be at least 2");
            }
        }
        if (argc >= 5) {
            fontPath = argv[4];
        }

        Simulation simulation(degree);
        std::size_t doctorCount = DataLoader::loadDoctors(doctorsPath, simulation.hospital());
        simulation.addArrivals(DataLoader::loadPatients(patientsPath));

        std::cout << "B-Tree minimum degree t = " << degree << "\n"
                  << "Doctors loaded: " << doctorCount << "\n"
                  << "Patients scheduled to arrive: " << simulation.pendingArrivals() << "\n";

        Visualizer visualizer(simulation, fontPath);
        visualizer.run();

        const Hospital& hospital = simulation.hospital();
        std::cout << "Final tick: " << simulation.getTime() << "\n"
                  << "Patients admitted: " << hospital.allPatients().size() + hospital.dischargedPatients().size()
                  << " (active patient B-Tree height " << hospital.patientTreeHeight() << ")\n"
                  << "Doctors: " << hospital.allDoctors().size()
                  << " (doctor B-Tree height " << hospital.doctorTreeHeight() << ")\n";
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
