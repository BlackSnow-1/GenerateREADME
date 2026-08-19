#include "GlobalSignals.h"

GlobalSignals* GlobalSignals::m_instance = nullptr;

GlobalSignals* GlobalSignals::instance()
{
    if (!m_instance) {
        m_instance = new GlobalSignals();
    }
    return m_instance;
}
