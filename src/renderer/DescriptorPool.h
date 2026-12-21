/**
 * @file DescriptorPool.h
 * @brief Wrapper RAII de VkDescriptorPool.
 */
#ifndef DESCRIPTOR_POOL_H
#define DESCRIPTOR_POOL_H

#include <vulkan/vulkan.h>
#include <cstdint>
#include <vector>

/**
 * @brief Posee un VkDescriptorPool y lo destruye al salir de ámbito.
 * @details Al destruir el pool se liberan también todos los descriptor sets asignados desde él.
 * @note El VkDevice usado en el constructor debe sobrevivir a este pool.
 */
class DescriptorPool {
public:
    /**
     * @param device     Dispositivo lógico (préstamo, no se destruye aquí).
     * @param poolSizes  Cuántos descriptores de cada tipo caben en el pool.
     * @param maxSets    Nº máximo de descriptor sets que se pueden asignar.
     * @param flags      Por defecto permite liberar sets individuales (FREE_DESCRIPTOR_SET_BIT).
     * @throws VulkanException si falla la creación.
     */
    DescriptorPool(VkDevice device,
                   const std::vector<VkDescriptorPoolSize>& poolSizes,
                   uint32_t maxSets,
                   VkDescriptorPoolCreateFlags flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT);
    ~DescriptorPool();

    DescriptorPool(const DescriptorPool&)            = delete;
    DescriptorPool& operator=(const DescriptorPool&) = delete;
    DescriptorPool(DescriptorPool&&)                 = delete;
    DescriptorPool& operator=(DescriptorPool&&)      = delete;

    [[nodiscard]] VkDescriptorPool get() const noexcept { return pool; }

    /// @brief Asigna un descriptor set con el layout dado. Lanza si el pool está agotado o fragmentado.
    [[nodiscard]] VkDescriptorSet allocate(VkDescriptorSetLayout layout) const;

    /// @brief Libera un set concreto. Solo válido si el pool se creó con FREE_DESCRIPTOR_SET_BIT.
    void freeSet(VkDescriptorSet set) const;

    /// @brief Devuelve todos los sets al pool de golpe (los handles anteriores dejan de ser válidos).
    void reset() const;

private:
    VkDevice                    device = VK_NULL_HANDLE; ///< Préstamo (non-owning).
    VkDescriptorPool            pool   = VK_NULL_HANDLE; ///< Propiedad de esta clase.
    VkDescriptorPoolCreateFlags flags  = 0;
};

#endif // DESCRIPTOR_POOL_H
