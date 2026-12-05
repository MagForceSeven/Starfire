# Starfire Action Vis

## General Description

This plugin is for managing and coordinating the visual display of certain information to players.

The key element of the system is the `Visualization`, a `UObject` derived class.
Other game systems that wish to "visualize" would have a reference to a `Visualization` class (or a relevant child class).
Those systems would then use the `VisManager` subsystem to create & queue instances of the `Visualization` classes.
They are assigned to a `VisQueue` which runs them sequentially one after another.
The `Visualization` then acts as an async task to do whatever is desired.
This could be as simple a UI that comes and goes on it's own, a dialog box that waits on user input or as complicated as an entire ability execution.

Wrapping other systems and UI within visualizations allows for a convenient way to sequence disparate elements against each other.
It can be simple to sequence multiple UI elements of the same type, but it can become more complicated to sequence diverse types of UI elements or systems that shouldn't directly interact with each other.

## Detailed Description
* Visualization - The primary object type controlling the over-time display of information to users
* VisTask - A smaller form of visualization, triggered from visualizations, to perform shared utility tasks
* VisToggle - An automated method of book-ending functionality that are started and ended along with the visualization
* VisQueue - Component that manages the running of visualizations
* VisManager - Subsystem that manages the running of VisQueue components

Future work for this plugin can be found [here](https://open.codecks.io/starfire/decks/51-starfire-action-vis), but there is no timeline for when this work may be addressed.
Pull requests and feature requests are happily accepted.

## Dependencies

There is a dependency on the Starfire Utilities plugin, also available from this repository.

## Detailed Usage

### Visualizations

`Visualizations` are the core unit of work for this plugin/system.
They are intended to encapsulate a (potentially complicated) visual sequence that might span across multiple domains like UI's, pawns, audio or even dialog boxes.

#### Lifetime

`Visualizations` are created by gameplay systems and then queued to run within the `VisManager`.
The `VisManager` has two utilities: `CreateVisualization` and `QueueVisualization`.
This allows the system to perform any extra configuration prior to it being added to the queue.
A helper function, `StartVisualization` is also available to streamline cases where calling Create & Queue immedidately are good enough.

Some template magic also supports the presence of an `OnCreate` function.
A class derived from `UVisualization` can declare an `OnCreate` function with any set of parameters.
Those parameters will then be required by calls to `CreateVisualization` or `StartVisualization`.
This function can also be made virtual if creating a `Visualization` type that is meant to act as the base for a family of related `Visualizations`.

Once started, the `Visualization` executes until it calls `FinishVisualization` at which point the next `Visualization` in the queue is started.
There is also a `FinishVisualizationWithError` function to standardize error reporting if the `Visualization` encounters a problem that should be reported/logged.

#### States

Visualizations exist in a number of states over its lifetime. Each state has a corresponding `BlueprintNativeEvent` that is triggered to allow derived classes to customize the `Visualizations` behavior.

* Pending - The initial state of the `Visualization` once it has been created but before it has been started.
In addition to the `OnCreate` function which is called immediately if it exists, a `BNE` `OnInitialize` is run once the `Visualization` is queued within the `VisManager`.
* Executing - The state of the `Visualization` while it is doing its work. `OnStart` event that is triggered when the `Visualization` changes to this state.
While any `Visualization` is Executing, the VisManager is considered "busy". While Executing, a custom `OnTick` event is run each frame if that's a convenient way to manage the work of the `Visualization`.
* Finished - The state of the `Visualization` after calling `FinishVisualization`. The `OnFinished` event is triggered when switching from Executing to Finished.
* Errored - A variation of the Finished state and is the state of the `Visualization` after calling `FinishVisualizationWithError`.
The `OnFinished` event is also triggered in this case, but additional members will have data with information about the error that was encountered.
* Settling - A variation of the Executing state. The 'OnSettle' event is triggered. See below for more details.

#### Settling

Only running `Visualization` back to back does not always produce the timing that is best for the visual or player experience.
This is where the Settle state comes in. It acts as a halfway point between Executing and Finished.
In most respects, the `Visualization` is considered to still be Executing, such as `OnTick` continuing to be called.
However, once Settle is started, the next `Visualization` in the queue is allowed to start Executing allowing for some time of overlap between the two processes.
At some point the `Visualization` should still call `FinishVisualization` to fully complete its execution.

### Vis Task

`VisTasks` are almost identical to `Visualizations`, except:
* They cannot be queued through the `VisManager` by game systems
* They can only be created by `Visualizations` or other `VisTasks`

`VisTasks` are meant to function as shared, utility visualizations with `ExposeOnSpawn` properties used to configure their behavior.
They go through the same set of states and trigger the same callbacks that `Visualizations` do.

A flag is available on `FinishVisualization', 'WaitOnTasks', that allow a `Visualization` to decide that it has completed its work but that for it to really be done, any pending `VisTasks` should be allowed to run their course.

*(
Some Historical Background: the antecedent system this plugin is based on, only had Visualizations.
Over the project's development, utility visualizations like these were created for a variety of purposes that were incredibly helpful.
However, having a single type would often cause confusion of what were legal visualizations to queue versus create.
Breaking these up allows for finer blueprint control and Editor UX for which blueprints are available in any given context.
)*

### Vis Toggle

Toggles are a simplified version of `VisTasks`. Two options are provided: a listing in the `Visualization` or during the execution of a `Visualization`.

When listed in a `Visualization` (as an instanced object), the toggle starts its work as the `Visualization` starts and stops when the `Visualization` stops.

When triggered during `Visualization` execution, the toggle starts when the blueprint node is used and stops when the `Visualization` stops.

Toggles can also be configured to stop when the `Visualization` begins to 'settle` instead of waiting for the full 'finish'.

Toggles of the same kind are also tracked across multiple visualizations to prevent undesirable effects from being stopped and restarted multiple times.
So if back-to-back visualizations have the same type of toggle, that toggle will not end with the first visualization and then restart with the second.
Instead it will start with the first visualization and end with the second.
*A pending task is to support toggles that are created in a way unassociated with a visualization which end the next time that a VisQueue goes entirely idle.*

### Vis Queue

The `VisQueue` component manages a sequence of `Visualizations`, starting the next instance when the active one has finsihed (or settled).
There will only ever being one 'executing' `Visualization`, but there may be zero or more that are still running as they 'settle'.

The order the queue executes its sequence of `Visualizations` is partly based on the order they are added to the queue,
but more largely controlled by the `VisPriority` tag. Depending on the granularity of tags, this can have a larger or smaller effect on the
order that `Visualizations` are played in. The priority could be entirely ignored and they would play entirely in queuing order.

### Vis Manager

The `VisManager` is a ticking world subsystem which manages one or more `VisQueue` components and acts as the primary access for interacting with the system as a whole.
It acts as a factory for creating instances of `Visualizations` or for checking the current state of the visualization system.

The three important states of the `VisManager` are: Busy, Running and Idle.
Idle is when there are no `Visualizations` currently active (in the Executing or Settle state).
Running is when there is a least one `Visualization` currently active.
Busy is where there is at least one `Visualization` in the Executing state.
*A pending task is to add delegates that would allow external systems to respond to changes in this state.*

The `VisManager` also has functions to pause and resume the execution of the `Visualizations` that are Executing or queued.

*A pending task is to actually support multiple VisQueue components and mechanisms to queue Visualizations to specific components.*

### Project Settings

The Starfire Action Vis Settings track two things: the order of the priority tags and the default actor type to spawn with a VisQueue component.

The order of VisPriority tags in the Settings are used to define the order that visualizations are played in within a `VisQueue`.

The default actor allows the project to configure an actor type that is spawned to provide a `VisQueue` component to the `VisManager`.
If no type is specified, there is still a backup that is spawned to guarantee at least one queue component.

*A pending task for this plugin is a more controllable way to provide these components without using a Actor spawned directly by the VisManager.*

## Components

### Runtime

_ActionVisStatics.h/cpp_

Public utilities to aid in interacting with the ActionVis plugin as a whole.

_VisManager.h/hpp/cpp_

The world subsystem that manages the collection of available Vis Queues and the construction of Visualizations.

_VisQueueComponent.h/cpp_

An Actor component that manages a collection of Visualizations.

_VisTask.h/cpp_

UObject class implementing VisTasks base class functionality.

_VisToggle.h/cpp_

UObject class implementing VisToggle base class functionality.

_Visualization.h/cpp_

UObject class implementing Visualizations base class functionality.

_ActionVisBase.h/cpp_

A private base class with the common states and functions shared by Visualizations & VisTasks.

_ActionVisKismetLibrary.h/cpp_

A private function library of runtime utilities needed to support the custom blueprint nodes.

_DefaultVisQueueActor.h/cpp_

A private actor with a VisQueue component that can be spawned if there is no default specified in the project settings.

_StarfireActionVisSettings.h/cpp_

Project settings for configuring the priority tags order and an optional Actor to spawn with a VisQueue component.

### Developer

This module has all the custom blueprint nodes which provide the UX for working with the Action Vis system from blueprint.

### Editor

This module supports the Editor tooling of this plugin. Currently just supporting the default event nodes of Visualizations, VisTasks and VisToggles.