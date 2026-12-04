#include "Patient.h"

#include <algorithm>
#include <stdexcept>

Patient::Patient(const std::string& name, int age, const std::string& dob,
                 int condition, int arrivalTime, int timeLimit)
    : name_(name), age_(age), dob_(dob), condition_(condition),
      arrivalTime_(arrivalTime), timeLimit_(timeLimit), lastEscalation_(arrivalTime),
      treatmentStart_(-1), dischargeTime_(-1), status_(PatientStatus::Waiting),
      assignedDoctor_(nullptr) {
    if (condition < HEALTHY || condition > CRITICAL || arrivalTime < 0 || timeLimit <= 0) {
        throw std::invalid_argument("Invalid patient condition, arrival time, or time limit");
    }
}

const std::string& Patient::getName() const { return name_; }
int Patient::getAge() const { return age_; }
const std::string& Patient::getDob() const { return dob_; }
int Patient::getCondition() const { return condition_; }
int Patient::getArrivalTime() const { return arrivalTime_; }
int Patient::getTimeLimit() const { return timeLimit_; }
int Patient::getTreatmentStart() const { return treatmentStart_; }
int Patient::getDischargeTime() const { return dischargeTime_; }
PatientStatus Patient::getStatus() const { return status_; }
Doctor* Patient::getAssignedDoctor() const { return assignedDoctor_; }
bool Patient::isCritical() const { return condition_ == CRITICAL; }
bool Patient::isHealthy() const { return condition_ == HEALTHY; }

int Patient::waitingTime(int now) const {
    return std::max(0, (treatmentStart_ < 0 ? now : treatmentStart_) - arrivalTime_);
}

bool Patient::tryWorsen(int now) {
    if (status_ != PatientStatus::Waiting || isCritical() || now - lastEscalation_ < timeLimit_) {
        return false;
    }
    ++condition_;
    lastEscalation_ = now;
    return true;
}

void Patient::startTreatment(Doctor* doctor, int now) {
    assignedDoctor_ = doctor;
    treatmentStart_ = now;
    status_ = PatientStatus::BeingSeen;
}

void Patient::discharge(int now) {
    dischargeTime_ = now;
    condition_ = HEALTHY;
    status_ = PatientStatus::Discharged;
    assignedDoctor_ = nullptr;
}

std::string Patient::statusString() const {
    if (status_ == PatientStatus::Waiting) return "Waiting";
    if (status_ == PatientStatus::BeingSeen) return "Being seen";
    return "Discharged";
}

bool PatientPriority::operator()(const Patient* a, const Patient* b) const {
    if (a->getCondition() != b->getCondition()) return a->getCondition() < b->getCondition();
    if (a->getArrivalTime() != b->getArrivalTime()) return a->getArrivalTime() > b->getArrivalTime();
    if (a->getName() != b->getName()) return a->getName() > b->getName();
    if (a->getAge() != b->getAge()) return a->getAge() > b->getAge();
    return a->getDob() > b->getDob();
}
