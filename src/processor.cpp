#include "processor.h"
#include "system_parser.h"

// Return the aggregate CPU utilization
float Processor::Utilization() {
  long active = SystemParser::ActiveJiffies();
  long total = SystemParser::Jiffies();

  // On first call, just seed the previous values and return 0
  if (prevTotal_ == 0) {
    prevActive_ = active;
    prevTotal_ = total;
    return 0.0;
  }

  long deltaActive = active - prevActive_;
  long deltaTotal = total - prevTotal_;

  prevActive_ = active;
  prevTotal_ = total;

  if (deltaTotal <= 0) return 0.0;
  float utilization = static_cast<float>(deltaActive) / static_cast<float>(deltaTotal);
  if (utilization < 0.0f) utilization = 0.0f;
  if (utilization > 1.0f) utilization = 1.0f;
  return utilization;
}
