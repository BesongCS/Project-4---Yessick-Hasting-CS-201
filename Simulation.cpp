#include "Simulation.h"

#include <algorithm>

Simulation::Simulation(int btreeDegree) : hospital_(btreeDegree) {}
Hospital& Simulation::hospital() { return hospital_; }
const Hospital& Simulation::hospital() const { return hospital_; }
int Simulation::getTime() const { return hospital_.getClock(); }
std::size_t Simulation::pendingArrivals() const { return pending_.size(); }
const std::vector<std::string>& Simulation::getLog() const { return log_; }

void Simulation::addArrivals(std::vector<std::unique_ptr<Patient>> arrivals) {
    for (auto& patient : arrivals) pending_.push_back(std::move(patient));
    std::stable_sort(pending_.begin(), pending_.end(), [](const auto& a, const auto& b) {
        return a->getArrivalTime() < b->getArrivalTime();
    });
}

bool Simulation::isFinished() const {
    return pending_.empty() && hospital_.waitingCount() == 0 && completions_.empty();
}

void Simulation::step() {
    if (isFinished()) return;
    log_.clear();
    if (hasStepped_) hospital_.advanceClock();
    hasStepped_ = true;
    spawnArrivals();
    updateConditions();
    completeTreatments();
    assignDoctors();
}

void Simulation::spawnArrivals() {
    while (!pending_.empty() && pending_.front()->getArrivalTime() <= getTime()) {
        auto patient = std::move(pending_.front());
        pending_.pop_front();
        const std::string name = patient->getName();
        if (hospital_.admitPatient(std::move(patient))) {
            logEvent(name + " arrived");
        } else {
            logEvent("Skipped duplicate patient " + name);
        }
    }
}

void Simulation::updateConditions() {
    if (hospital_.waitingCount() == 0) return;
    bool changed = false;
    for (Patient* patient : hospital_.waitingPatients()) {
        if (patient->tryWorsen(getTime())) {
            changed = true;
            logEvent(patient->getName() + " escalated to " + std::to_string(patient->getCondition()));
        }
    }
    if (changed) hospital_.rebuildWaitingQueue();
}

void Simulation::completeTreatments() {
    while (!completions_.empty() && completions_.top().tick <= getTime()) {
        Doctor* doctor = completions_.top().doctor;
        completions_.pop();
        Patient* patient = doctor->finishTreatment(getTime());
        hospital_.recordDischarge(patient);
        logEvent(patient->getName() + " discharged");
    }
}

void Simulation::assignDoctors() {
    if (hospital_.waitingCount() == 0) return;
    for (Doctor* doctor : hospital_.allDoctors()) {
        if (!doctor->isAvailable(getTime())) continue;
        Patient* patient = hospital_.popNextPatient();
        if (!patient) break;
        doctor->assign(patient, getTime());
        completions_.push({doctor->getBusyUntil(), nextCompletion_++, doctor});
        logEvent(doctor->getName() + " started treating " + patient->getName());
    }
}

void Simulation::logEvent(const std::string& message) {
    log_.push_back("[" + std::to_string(getTime()) + "] " + message);
}
