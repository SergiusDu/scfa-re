# The graph of the work

## What it is for

Everything that a build, a check and a workflow does is one graph without a circle: what needs what, who makes what, who
judges whom. It answers what a change starts, whether a cheap check stands behind a dear step, and by which path something
forbidden is reached. It is made from the [description](../description/one-description-of-what-is-built.md), the files and
the plan; nobody writes it by hand.

## How it works

```mermaid
flowchart LR
  A[cheap checks] --> B[shared work, once] --> C[heavy work] --> D[what only the end can show]
```

`tools/work-graph` is a module of its own. It knows neither CMake nor this project: sources of steps are adapters, among
them the description, CMake's own answer, Ninja's plan and the jobs of the workflows. A question gets an answer with its
proof:

| Answer | Means |
|---|---|
| satisfied | holds in every form that was asked for |
| violated | with the nodes, the edges and the shortest path that shows it |
| incomplete | a form, a file or a relation is not known. It never counts as a yes |

## What always holds

1. **Types.** A thing has one name. Each edge fits both of its ends, in each form.
2. **No circle** in making, linking and calling.
3. **One maker** for each file.
4. **A judge comes first:** whom it protects waits for its yes, whatever it costs. A judge waits only for its tool, its
   evidence and what it judges.
5. **Cheap before dear, shared once:** the four groups of the picture, in this order.
6. **A job or phase** is a begin and an end, and its content lies between. "After its end" and "after its success" differ.
7. **Everything is covered:** a view says what it saw. Two views of one thing are compared field by field, never by a count.

## Questions for others

- *What does this change start?* The base of [checks that stay fast](../proof/no-way-back-to-slow-checks.md).
- *Can A reach B, in which form, by which path?* For the code of the game: may the handling of input reach a lock?

## Decisions

| Decision | Why | Refused |
|---|---|---|
| a list of all paths is judged by a program of ours | the rules are few, and each edge is looked at once | a graph database: a service beside the build |
| compared with every order of work of small graphs, once | the short check could be wrong where nobody looks | trust in the tests alone |
| a full formal model is prepared by the types, not built | the graph of one commit is finite and judged whole | TLA+ at each build |

## Not built yet

The module `tools/work-graph` and its sources. The order of the checks holds today by the phases of the
[build](../README.md#phases) and the gate of the plan.
