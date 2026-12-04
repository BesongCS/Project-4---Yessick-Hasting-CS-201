#include "Hospital.h"

#include <utility>

Hospital::Hospital(int btreeDegree)
    : clock_(0),
      degree_(btreeDegree),
      patientTree_(btreeDegree),
      doctorTree_(btreeDegree) {}

int Hospital::getClock() const { return clock_; }
int Hospital::getBTreeDegree() const { return degree_; }
int Hospital::patientTreeHeight() const { return patientTree_.height(); }
int Hospital::doctorTreeHeight() const { return doctorTree_.height(); }

// Moves the hospital clock forward by one tick.
void Hospital::advanceClock() { ++clock_; }

// Takes ownership of the doctor and indexes it in the doctor B-Tree; returns false if the key exists.
bool Hospital::addDoctor(std::unique_ptr<Doctor> doctor) {
    Doctor* raw = doctor.get();
    if (!doctorTree_.insert(DoctorKey(*doctor), raw)) {
        return false;
    }
    doctorStore_.push_back(std::move(doctor));
    return true;
}

// Takes ownership of the patient, indexes it in the patient B-Tree, and queues it; returns false if the key exists.
bool Hospital::admitPatient(std::unique_ptr<Patient> patient) {
    Patient* raw = patient.get();
    if (!patientTree_.insert(PatientKey(*patient), raw)) {
        return false;
    }
    patientStore_.push_back(std::move(patient));
    waitingQueue_.push(raw);
    return true;
}

// Looks up an active patient in the patient B-Tree; returns nullptr if not found.
Patient* Hospital::findPatient(const PatientKey& key) const {
    Patient** found = patientTree_.search(key);
    return found != nullptr ? *found : nullptr;
}

// Looks up a doctor in the doctor B-Tree; returns nullptr if not found.
Doctor* Hospital::findDoctor(const DoctorKey& key) const {
    Doctor** found = doctorTree_.search(key);
    return found != nullptr ? *found : nullptr;
}

// Returns every doctor in sorted key order by walking the doctor B-Tree.
std::vector<Doctor*> Hospital::allDoctors() const {
    std::vector<Doctor*> result;
    doctorTree_.forEach([&result](const DoctorKey&, Doctor*& doctor) {
        result.push_back(doctor);
    });
    return result;
}

// Returns every active patient in sorted key order by walking the patient B-Tree.
std::vector<Patient*> Hospital::allPatients() const {
    std::vector<Patient*> result;
    patientTree_.forEach([&result](const PatientKey&, Patient*& patient) {
        result.push_back(patient);
    });
    return result;
}

// Returns the waiting patients from highest to lowest priority without changing the queue.
std::vector<Patient*> Hospital::waitingPatients() const {
    WaitingQueue copy = waitingQueue_;
    std::vector<Patient*> result;
    result.reserve(copy.size());
    while (!copy.empty()) {
        result.push_back(copy.top());
        copy.pop();
    }
    return result;
}

// Returns how many patients are waiting.
std::size_t Hospital::waitingCount() const { return waitingQueue_.size(); }

// Removes and returns the highest priority waiting patient, or nullptr if none are waiting.
Patient* Hospital::popNextPatient() {
    if (waitingQueue_.empty()) {
        return nullptr;
    }
    Patient* next = waitingQueue_.top();
    waitingQueue_.pop();
    return next;
}

// Rebuilds the priority queue so it reflects conditions that changed this tick.
void Hospital::rebuildWaitingQueue() {
    WaitingQueue fresh;
    patientTree_.forEach([&fresh](const PatientKey&, Patient*& patient) {
        if (patient->getStatus() == PatientStatus::Waiting) {
            fresh.push(patient);
        }
    });
    waitingQueue_ = std::move(fresh);
}

// Removes a discharged patient from the active tree and retains the record.
void Hospital::recordDischarge(Patient* patient) {
    if (patientTree_.erase(PatientKey(*patient))) {
        discharged_.push_back(patient);
    }
}

// Returns the patients discharged so far in discharge order.
const std::vector<Patient*>& Hospital::dischargedPatients() const { return discharged_; }
