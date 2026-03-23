#ifndef OBSERVABLEMIXIN_H
#define OBSERVABLEMIXIN_H

#include "observer.h"
#include <vector>
#include <algorithm>

class ObservableMixin {
public:
    virtual ~ObservableMixin() = default;

    void addObserver(Observer* observer) {
        m_observers.push_back(observer);
    }

    void removeObserver(Observer* observer) {
        auto it = std::find(m_observers.begin(), m_observers.end(), observer);
        if (it != m_observers.end()) {
            m_observers.erase(it);
        }
    }

    void notifyObservers() {
        for (Observer* observer : m_observers) {
            observer->onSubjectChanged();
        }
    }

protected:
    std::vector<Observer*> m_observers;
};

#endif // OBSERVABLEMIXIN_H
