#pragma once

#include <memory>

#include <vector>

namespace suz
{
	class MarkAliveObject
	{
	public:
		MarkAliveObject() : m_isAlive(std::make_shared<bool>(true)) {}
		virtual ~MarkAliveObject() = default;

		virtual void Destroy() = 0;

		inline bool IsDestroyed() const { return !(*m_isAlive); }
		inline bool IsAlive() const { return *m_isAlive; }
		inline std::shared_ptr<bool> GetValidPtr() { return m_isAlive; }

	protected:
		std::shared_ptr<bool> m_isAlive;
	};
}