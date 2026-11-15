#pragma once

#include "BaseObject.h"
#include "SuzzaTypes.h"

#include <vulkan/vulkan.h>
#include <vector>

namespace suz
{
	class Descriptor : public BaseObject
	{
	public:
		Descriptor(const VkDevice& Device);
		~Descriptor();

		void InitDescriptor();

		virtual void Destroy() override;

		void UpdateBindlessDescriptor(const VkImageView& ImageView, const VkSampler& Sampler, uint32 SlotIndex);

	private:
		void CreateSceneDescriptorPool();
		void CreateCameraDescriptorSets();
		void CreateLightDescriptorSets();

		void CreateBindlessDescriptorPool();
		void CreateBindlessDescriptorSets();

		const VkDevice& m_device;

		VkDescriptorPool m_sceneDescriptorPool = {};
		Vector<VkDescriptorSet> m_cameraDescriptorSet = {};
		Vector<VkDescriptorSet> m_lightDescriptorSet = {};

		VkDescriptorPool m_bindlessDescriptorPool = {};
		VkDescriptorSet m_bindlessDescriptorSet = {};

	public:
		inline const VkDescriptorPool& GetSceneDescriptorPool() const { return m_sceneDescriptorPool; }
		inline const Vector<VkDescriptorSet>& GetCameraDescriptorSets() const { return m_cameraDescriptorSet; }
		inline const VkDescriptorSet& GetCameraDescriptorSetElement(uint32 Index) const { return m_cameraDescriptorSet[Index]; }

		inline const Vector<VkDescriptorSet>& GetLightDescriptorSets() const { return m_lightDescriptorSet; }
		inline const VkDescriptorSet& GetLightDescriptorSetElement(uint32 Index) const { return m_lightDescriptorSet[Index]; }

		inline const VkDescriptorPool& GetBindlessDescriptorPool() const { return m_bindlessDescriptorPool; }
		inline const VkDescriptorSet& GetBindlessDescriptorSets() const { return m_bindlessDescriptorSet; }
	};
}