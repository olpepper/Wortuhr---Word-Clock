#pragma once

#include "config/AppConfig.h"

namespace wortuhr {

class ConfigStore {
 public:
  bool load(AppConfig &config);
  bool save(const AppConfig &config);
  bool loadCustomAnimation(CustomAnimation &animation);
  bool saveCustomAnimation(const CustomAnimation &animation);
};

}  // namespace wortuhr

