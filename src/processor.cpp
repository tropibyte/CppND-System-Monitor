#include "processor.h"
#include "system_parser.h"

// Return the aggregate CPU utilization
float Processor::Utilization() {
  long active = SystemParser::ActiveJiffies();
  long total = SystemParser::Jiffies();

  long deltaActive = active - prevActive_;
  long deltaTotal = total - prevTotal_;

  prevActive_ = active;
  prevTotal_ = total;

  if (deltaTotal == 0) return 0.0;
  return static_cast<float>(deltaActive) / static_cast<float>(deltaTotal);
}
