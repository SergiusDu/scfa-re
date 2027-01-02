// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Decodes workflow and action YAML into owned facts with source locations.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#workflow-rules

#include "read-workflow.h"

#include "read-build-text.h"
#include "yaml-comments.h"
#include "workflow-values.h"

namespace architecture_check
{
  namespace
  {
    class WorkflowYaml : WorkflowValues
    {
    public:
      WorkflowYaml(
        std::string_view path,
        std::string_view bytes
      )
        : WorkflowValues(path, bytes)
      {}

      WorkflowFile Read(
        std::string_view path,
        WorkflowKind kind,
        std::string_view bytes
      ) const
      {
        WorkflowFile file{.path = std::string(path), .kind = kind};
        Fields(yaml_.Root(), [&](std::string_view key, Node node) {
          if (kind == WorkflowKind::Action || key != "jobs") {
            Expressions(node, key, file.expressions);
          }
          if (key == "name") {
            file.name = Scalar(node);
          } else if (kind == WorkflowKind::Workflow) {
            if (key == "on") {
              file.triggers = Triggers(node);
            } else if (key == "cache-mode") {
              file.cacheMode = Scalar(node);
            } else if (key == "permissions") {
              file.permissions = Permissions(node);
            } else if (key == "env") {
              file.env = Map(node);
            } else if (key == "defaults") {
              file.shell = DefaultShell(node);
            } else if (key == "jobs") {
              Fields(node, [&](std::string_view name, Node job) {
                file.jobs.push_back(Job(file.path, name, job));
              });
            }
          } else if (key == "inputs") {
            file.defaults = InputDefaults(node);
          } else if (key == "runs") {
            Fields(node, [&](std::string_view field, Node value) {
              if (field == "steps") {
                file.steps = Steps(file.path, value);
              } else if (field == "image") {
                file.actionImage = Scalar(value);
              }
            });
          }
        });
        file.comments = ReadWorkflowComments(yaml_, bytes);
        return file;
      }

    private:
      std::optional<WorkflowScalar> DefaultShell(
        Node node
      ) const
      {
        std::optional<WorkflowScalar> shell;
        Fields(node, [&](std::string_view part, Node run) {
          if (part == "run") {
            Fields(run, [&](std::string_view key, Node value) {
              if (key == "shell") {
                shell = Scalar(value);
              }
            });
          }
        });
        return shell;
      }

      WorkflowScalar Environment(
        Node node
      ) const
      {
        if (yaml_.Value(node).IsScalar()) {
          return Scalar(node);
        }
        WorkflowScalar environment{{}, yaml_.Line(node), yaml_.Line(node)};
        Fields(node, [&](std::string_view key, Node value) {
          if (key == "name") {
            environment = Scalar(value);
          }
        });
        return environment;
      }

      std::vector<WorkflowTrigger> Triggers(
        Node node
      ) const
      {
        std::vector<WorkflowTrigger> triggers;
        const auto value = yaml_.Value(node);
        if (value.IsScalar() || value.node.is_seq()) {
          for (auto& event : List(node, true).value) {
            triggers.push_back({.event = std::move(event)});
          }
        } else {
          Fields(node, [&](std::string_view name, Node options) {
            WorkflowTrigger trigger{
              .event = {std::string(name), yaml_.Line(options), yaml_.ScalarLine(yaml_.Key(options))}
            };
            const auto setting = yaml_.Value(options);
            if (!setting.key && setting.node.is_seq() && name == "schedule") {
              // The schedule contains cron entries and has no path filters.
            } else if (setting.key || !setting.node.has_val() || !setting.node.val_is_null()) {
              Fields(options, [&](std::string_view key, Node field) {
                trigger.settings.push_back({std::string(key), yaml_.Line(field), yaml_.ScalarLine(yaml_.Key(field))});
                if (key == "paths") {
                  trigger.paths = List(field);
                } else if (key == "paths-ignore") {
                  trigger.pathsIgnore = List(field);
                } else if (key == "workflows") {
                  trigger.workflows = List(field);
                } else if (key == "inputs") {
                  trigger.defaults = InputDefaults(field);
                }
              });
            }
            triggers.push_back(std::move(trigger));
          });
        }
        return triggers;
      }

      WorkflowMap InputDefaults(
        Node node
      ) const
      {
        WorkflowMap values{{}, yaml_.Line(node)};
        Fields(node, [&](std::string_view name, Node input) {
          Fields(input, [&](std::string_view key, Node value) {
            if (key == "default") {
              values.value.emplace(name, Scalar(value));
            }
          });
        });
        return values;
      }

      WorkflowPermissions Permissions(
        Node node
      ) const
      {
        if (yaml_.Value(node).IsScalar()) {
          return {.line = yaml_.Line(node), .all = Scalar(node)};
        }
        return {.line = yaml_.Line(node), .scopes = Map(node)};
      }

      WorkflowRunner Runner(
        Node node
      ) const
      {
        WorkflowRunner runner{.line = yaml_.Line(node)};
        const auto value = yaml_.Value(node);
        if (!value.key && value.node.is_map()) {
          Fields(node, [&](std::string_view key, Node field) {
            if (key == "group") {
              runner.group = Scalar(field);
            } else if (key == "labels") {
              runner.labels = List(field, true);
            }
          });
        } else {
          runner.labels = List(node, true);
        }
        return runner;
      }

      WorkflowContainer Container(
        Node node
      ) const
      {
        WorkflowContainer container{.line = yaml_.Line(node)};
        if (yaml_.Value(node).IsScalar()) {
          container.image = Scalar(node);
          return container;
        }
        Fields(node, [&](std::string_view key, Node field) {
          if (key == "image") {
            container.image = Scalar(field);
          } else if (key == "credentials") {
            container.credentials = Map(field);
          } else if (key == "env") {
            container.env = Map(field);
          } else if (key == "ports") {
            container.ports = List(field);
          } else if (key == "volumes") {
            container.volumes = List(field);
          } else if (key == "options") {
            container.options = Scalar(field);
          }
        });
        return container;
      }

      WorkflowJob Job(
        std::string_view path,
        std::string_view name,
        Node node
      ) const
      {
        WorkflowJob job{.id = {std::string(name), yaml_.Line(node), yaml_.ScalarLine(yaml_.Key(node))}};
        Fields(node, [&](std::string_view key, Node field) {
          if (key == "cache-mode") {
            job.cacheMode = Scalar(field);
          } else if (key == "needs") {
            job.needs = List(field, true);
          } else if (key == "if") {
            job.condition = Condition(field);
          } else if (key == "permissions") {
            job.permissions = Permissions(field);
          } else if (key == "runs-on") {
            job.runner = Runner(field);
          } else if (key == "strategy") {
            Fields(field, [&](std::string_view setting, Node value) {
              const auto matrix = yaml_.Value(value);
              if (setting == "matrix" && !matrix.key && matrix.node.is_map()) {
                Fields(value, [&](std::string_view axis, Node items) {
                  const auto values = yaml_.Value(items);
                  if (values.key || !values.node.is_seq() || axis == "exclude") {
                    return;
                  }
                  if (axis == "include") {
                    Items(items, [&](Node item) {
                      if (const auto entries = yaml_.Value(item); !entries.key && entries.node.is_map()) {
                        WorkflowMap row{{}, yaml_.Line(item)};
                        Fields(item, [&](std::string_view name, Node value) {
                          if (yaml_.Value(value).IsScalar()) {
                            row.value.emplace(name, Scalar(value));
                          }
                        });
                        job.matrixIncludes.push_back(std::move(row));
                      }
                    });
                    return;
                  }
                  WorkflowList list{{}, yaml_.Line(items)};
                  Items(items, [&](Node item) {
                    if (yaml_.Value(item).IsScalar()) {
                      list.value.push_back(Scalar(item));
                    }
                  });
                  job.matrix.emplace(axis, std::move(list));
                });
              }
            });
          } else if (key == "container") {
            job.container = Container(field);
          } else if (key == "services") {
            Fields(field, [&](std::string_view, Node service) {
              job.services.push_back(Container(service));
            });
          } else if (key == "uses") {
            job.uses = Scalar(field);
          } else if (key == "steps") {
            job.steps = Steps(path, field);
          } else if (key == "env") {
            job.env = Map(field);
          } else if (key == "environment") {
            job.environment = Environment(field);
          } else if (key == "continue-on-error") {
            job.continueOnError = Scalar(field);
          } else if (key == "defaults") {
            job.shell = DefaultShell(field);
          }
        });
        Expressions(node, name, job.expressions);
        return job;
      }

      std::vector<WorkflowStep> Steps(
        std::string_view path,
        Node node
      ) const
      {
        std::vector<WorkflowStep> steps;
        Items(node, [&](Node item) {
          WorkflowStep step{.line = yaml_.Line(item)};
          Fields(item, [&](std::string_view key, Node field) {
            if (key == "name") {
              step.name = Scalar(field);
            } else if (key == "if") {
              step.condition = Condition(field);
            } else if (key == "uses") {
              step.uses = Scalar(field);
            } else if (key == "with") {
              step.inputs = Map(field);
            } else if (key == "env") {
              step.env = Map(field);
            } else if (key == "run") {
              step.run = ReadWorkflowRun(path, Scalar(field));
            } else if (key == "shell") {
              step.shell = Scalar(field);
            } else if (key == "working-directory") {
              step.workingDirectory = Scalar(field);
            } else if (key == "continue-on-error") {
              step.continueOnError = Scalar(field);
            }
          });
          steps.push_back(std::move(step));
        });
        return steps;
      }
    };
  } // namespace

  std::expected<WorkflowFile, Fault> ReadWorkflow(
    std::string_view path,
    std::string_view bytes,
    WorkflowKind kind
  )
  {
    try {
      return WorkflowYaml(path, bytes).Read(path, kind, bytes);
    } catch (const yaml::Error& error) {
      // A parser error at EOF can point beyond the last line of the input.
      const auto lines = static_cast<std::size_t>(std::ranges::count(bytes, '\n')) + 1;
      const auto line = static_cast<int>(std::min(lines, static_cast<std::size_t>(error.line)));
      return std::unexpected(
        Fault{
          std::string(kWorkflowSyntax), std::string(path), line, "", error.text, "Correct the workflow or action YAML"
        }
      );
    }
  }
} // namespace architecture_check
