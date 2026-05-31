#pragma once

namespace umb::billing {

struct PricingRules {
  double storage_inr_per_mb_month = 0.02;
  double upload_inr = 0.001;
  double download_inr = 0.0005;
  double delete_inr = 0.0002;
};

}  // namespace umb::billing
