#pragma once

#include <mutex>
#include <shared_mutex>
#include <vector>

namespace SynesthesiaFramework
{
    template <typename T>
    class ThreadSafeList
    {
    public:
        class Reader
        {
        public:
            const std::vector<T>& GetList() const { return m_arrList; }

        private:
            Reader(const ThreadSafeList& list) : m_tLock(list.m_tListLock), m_arrList(list.m_arrList) {}

            std::shared_lock<std::shared_mutex> m_tLock;
            const std::vector<T>&               m_arrList;

            friend class ThreadSafeList;
        };

        class Writer
        {
        public:
            std::vector<T>& GetList() { return m_arrList; }

        private:
            Writer(ThreadSafeList& list) : m_tLock(list.m_tListLock), m_arrList(list.m_arrList) {}

            std::unique_lock<std::shared_mutex> m_tLock;
            std::vector<T>&                     m_arrList;

            friend class ThreadSafeList;
        };

        Reader GetReader() const { return Reader(*this); }
        Writer GetWriter() { return Writer(*this); }

    private:
        std::vector<T>              m_arrList;
        mutable std::shared_mutex   m_tListLock;
    };
}
