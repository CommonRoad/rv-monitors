#pragma once

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

class Hydra2Monitor;

/**
 * Monitors which currently store verdicts. After each step, only these monitors have to be visited to remove verdicts
 * that can no longer be requested. Most monitors store no verdicts, in particular those for the values of quantified
 * variables which were not evaluated in the last steps.
 */
class VerdictStorageRegistry {
  public:
    /**
     * Membership of a monitor in the registry. A copy of a monitor uses the same registry, but is not registered.
     */
    class Membership {
      public:
        Membership() = default;
        Membership(const Membership &other) : registry(other.registry) {}
        Membership &operator=(const Membership &other) {
            if (this != &other)
                setRegistry(other.registry);
            return *this;
        }
        ~Membership() { remove(); }

        /** Assigns the registry; the monitor is removed from its previous registry. */
        void setRegistry(std::shared_ptr<VerdictStorageRegistry> newRegistry) {
            remove();
            registry = std::move(newRegistry);
        }

        /** Registers the monitor unless it is already registered. */
        void add(Hydra2Monitor *monitor) {
            if (registered or !registry)
                return;
            index = registry->entries.size();
            registry->entries.emplace_back(monitor, this);
            registered = true;
        }

        /** Removes the monitor from the registry. The last entry takes its place. */
        void remove() {
            if (!registered)
                return;
            auto &entries{registry->entries};
            entries[index] = entries.back();
            entries[index].second->index = index;
            entries.pop_back();
            registered = false;
        }

      private:
        std::shared_ptr<VerdictStorageRegistry> registry; //**< Registry shared by all monitors of a Hydra2 instance. */
        size_t index{0};                                  //**< Position in the registry if registered. */
        bool registered{false};                           //**< Whether the monitor is registered. */
    };

    /**
     * Removes verdicts of the registered monitors that can no longer be requested after the roots evaluated a step.
     *
     * @param stepNumber Step evaluated by the roots.
     * @param timeStamp Time stamp of the step.
     */
    void pruneVerdicts(size_t stepNumber, size_t timeStamp);

  private:
    std::vector<std::pair<Hydra2Monitor *, Membership *>> entries; //**< Registered monitors. */
};
