#pragma once

#include <string>
#include <CLI/CLI.hpp>
#include <memory>

namespace mt_kahypar::tools {

class CommandGroup {
 public:
  explicit CommandGroup(CLI::App& app) :
    _app(app) {
    _app.require_subcommand(1, 1);
  }

  CommandGroup addGroup(
      const std::string& name,
      const std::string& description) {

    return CommandGroup(*_app.add_subcommand(name, description));
  }

  template<class Operation>
  void add(const std::string& name) {
    auto& cmd = *_app.add_subcommand(name, Operation::description);

    auto operation = std::make_shared<Operation>();

    operation->registerOptions(cmd);

    cmd.callback([operation]() {
      operation->execute();
    });
  }

 private:
  CLI::App& _app;
};

}