#include "Doctor.h"
#include "Patient.h"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>

Doctor::Doctor(const std::string& name, int age, const std::string& dob,
               int skill, int shiftStart, int shiftEnd)
    : name_(name), age_(age), dob_(dob), skill_(skill), shiftStart_(shiftStart),
      shiftEnd_(shiftEnd), busyUntil_(-1), currentPatient_(nullptr) {
    if (skill < MIN_SKILL || skill > MAX_SKILL || shiftStart < 0 ||
        shiftStart >= TICKS_PER_DAY || shiftEnd < 0 || shiftEnd > TICKS_PER_DAY ||
        shiftStart == shiftEnd) {
        throw std::invalid_argument("Invalid doctor skill or shift");
    }
}

const std::string& Doctor::getName() const { return name_; }
int Doctor::getAge() const { return age_; }
const std::string& Doctor::getDob() const { return dob_; }
int Doctor::getSkill() const { return skill_; }
int Doctor::getShiftStart() const { return shiftStart_; }
int Doctor::getShiftEnd() const { return shiftEnd_; }
int Doctor::getBusyUntil() const { return busyUntil_; }
Patient* Doctor::getCurrentPatient() const { return currentPatient_; }

bool Doctor::isOnShift(int now) const {
    int hour = now % TICKS_PER_DAY;
    if (shiftStart_ < shiftEnd_) return hour >= shiftStart_ && hour < shiftEnd_;
    return hour >= shiftStart_ || hour < shiftEnd_;
}

bool Doctor::isBusy() const { return currentPatient_ != nullptr; }
bool Doctor::isAvailable(int now) const { return isOnShift(now) && !isBusy(); }
bool Doctor::isDoneAt(int now) const { return isBusy() && now >= busyUntil_; }

int Doctor::treatTime(const Patient& patient) const {
    return std::max(1, 3 + patient.getCondition() - skill_);
}

void Doctor::assign(Patient* patient, int now) {
    currentPatient_ = patient;
    busyUntil_ = now + treatTime(*patient);
    patient->startTreatment(this, now);
}

Patient* Doctor::finishTreatment(int now) {
    Patient* patient = currentPatient_;
    patient->discharge(now);
    currentPatient_ = nullptr;
    busyUntil_ = -1;
    return patient;
}

std::string Doctor::shiftString() const {
    std::ostringstream out;
    out << std::setfill('0') << std::setw(2) << shiftStart_ << ":00-"
        << std::setw(2) << shiftEnd_ << ":00";
    return out.str();
}
