#pragma once
#include <array>
#include <ranges>

#include "RenderPassTask.h"
#include "RenderPassTaskFactory.h"
#include "SingletonSpinLock.h"
#include "Texture.h"
#include "Texture2D.h"
#include "TexturePair.h"

#include "DeferredRenderPassTask.generated.h"

namespace Engine
{
    static constexpr size_t                                g_deferred_count  = 4;
    static constexpr std::array<eFormat, g_deferred_count> g_deferred_format = { TEX_FORMAT_R32G32B32A32_FLOAT,
                                                                                 TEX_FORMAT_R8G8B8A8_UNORM,
                                                                                 TEX_FORMAT_R8G8B8A8_UNORM,
                                                                                 TEX_FORMAT_R32G32B32A32_FLOAT };

    ECLASS(virtual)
    struct ENGINE_DEFERREDRENDERPASSTASK_API DeferredRenderPassTask : public RenderPassTask
    {
        GENERATE_BODY
    public:
        DeferredRenderPassTask();

        DeferredRenderPassTask( const DeferredRenderPassTask& ) = delete;
        DeferredRenderPassTask& operator=( const DeferredRenderPassTask& ) = delete;

        DeferredRenderPassTask( DeferredRenderPassTask&& other ) noexcept
            : m_gi_ticket_( std::move( other.m_gi_ticket_ ) ),
              m_local_param_pool_ticket_( std::move( other.m_local_param_pool_ticket_ ) ),
              m_instance_pool_ticket_( std::move( other.m_instance_pool_ticket_ ) ),
              m_texture_record_ticket_( std::move( other.m_texture_record_ticket_ ) )
        {
            m_local_param_pool_     = std::move( other.m_local_param_pool_ );
            m_instance_pool_        = std::move( other.m_instance_pool_ );
            m_visible_pool_         = std::move( other.m_visible_pool_ );
            m_heaps_                = std::move( other.m_heaps_ );
            m_used_shader_textures_ = std::move( other.m_used_shader_textures_ );

            m_light_pass_shader_raw_ = std::move( other.m_light_pass_shader_raw_ );
            for ( size_t i = 0; i < std::size( m_deferred_render_targets_raw_ ); ++i )
            {
                m_deferred_render_targets_raw_[ i ] = std::move( other.m_deferred_render_targets_raw_[ i ] );
            }
            m_deferred_depth_raw_ = std::move( other.m_deferred_depth_raw_ );
        }

        DeferredRenderPassTask& operator=(DeferredRenderPassTask&& other) noexcept
        {
            m_gi_ticket_               = std::move( other.m_gi_ticket_ );
            m_local_param_pool_ticket_ = std::move( other.m_local_param_pool_ticket_ );
            m_instance_pool_ticket_    = std::move( other.m_instance_pool_ticket_ );
            m_texture_record_ticket_   = std::move( other.m_texture_record_ticket_ );

            m_local_param_pool_     = std::move( other.m_local_param_pool_ );
            m_instance_pool_        = std::move( other.m_instance_pool_ );
            m_visible_pool_         = std::move( other.m_visible_pool_ );
            m_heaps_                = std::move( other.m_heaps_ );
            m_used_shader_textures_ = std::move( other.m_used_shader_textures_ );

            m_light_pass_shader_raw_        = std::move( other.m_light_pass_shader_raw_ );
            for (size_t i = 0; i < std::size( m_deferred_render_targets_raw_ ); ++i)
            {
                m_deferred_render_targets_raw_[i] = std::move( other.m_deferred_render_targets_raw_[i] );                
            }
            m_deferred_depth_raw_           = std::move( other.m_deferred_depth_raw_ );

            return *this;
        }

        void Run( float                                                             dt,
                  bool                                                              shader_bypass,
                  RenderMap const                                                  *domain_map,
                  const aligned_vector<const StructuredBufferDecorator *>          &additional_sbs,
                  const Graphics::SBs::LocalParamSB                                &local_param,
                  const ObjectPredication                                          &predicate,
                  const ContextSetupFunction                                       &prerender_predicate,
                  const ContextSetupFunction                                       &postrender_predicate,
                  const std::unordered_map<std::string_view, ContextSetupFunction> &prerender_predicates,
                  const std::unordered_map<std::string_view, ContextSetupFunction> &postrender_predicates ) override;
        
        void Cleanup() override;
        void SetTexture( Resources::Texture2D* tex, const size_t slot );
        void SetDepthStencil( Resources::Texture2D* tex );
        void SetLightShader( Resources::Shader* shader );

    private:
        // Keyed by the per-(shader, mesh) instance list so each mesh draws only its own instances. Refers to the
        // render map's instance pairs (alive until the next PreUpdate) instead of copying them.
        using IntermediateShaderMap = concurrent_fast_pool_map<const aligned_vector<InstancePair> *, aligned_vector<const InstancePair *>>;

        inline void PredicateObject( const ObjectPredication &predicate,
                                     RenderMap const         *domain_map,
                                     uint64_t                &instance_count,
                                     IntermediateShaderMap   &out_map ) const;
        inline void
        StartPhase_MultiThread( float                                                             dt,
                                bool                                                              shader_bypass,
                                const Resources::Shader                                          *shader,
                                const Resources::Mesh                                            *mesh,
                                const aligned_vector<const StructuredBufferDecorator *>          &additional_sbs,
                                const Graphics::SBs::LocalParamSB                                &local_param,
                                const ContextSetupFunction                                       &prerender_predicate,
                                const ContextSetupFunction                                       &postrender_predicate,
                                const std::unordered_map<std::string_view, ContextSetupFunction> &prerender_predicates,
                                const std::unordered_map<std::string_view, ContextSetupFunction> &postrender_predicates,
                                const aligned_vector<const InstancePair *>                       &instance_pairs );

        // Draws one batch starting at instance_resolved (as many instances as fit the texture slots of one heap
        // block) and returns how many it drew.
        inline size_t MaterialPass_Multithread( float                                                 dt,
                                           bool                                                  shader_bypass,
                                           size_t                                                instance_count,
                                           size_t                                                instance_resolved,
                                           StructuredBufferTypeProxy<Graphics::SBs::InstanceSB> &instance_buffer,
                                           StructuredBufferTypeProxy<Graphics::SBs::VisibleSB>  &visible_buffer,
                                           const StructuredBufferTypeProxy<Graphics::SBs::InstanceSB> *kept_instances,
                                           const Resources::Shader                              *shader,
                                           const Resources::Mesh                                *mesh,
                                           const IGraphicContext               *context,
                                           const aligned_vector<Graphics::SBs::InstanceSB *>    &instances,
                                           const aligned_vector<TexturePair>                    &texture_pairs,
                                           const aligned_vector<uint32_t>                       &gpu_indices );

        inline void LightPass( 
                        const float                                                       dt,
                        const bool                                                        shader_bypass,
                        const aligned_vector<const StructuredBufferDecorator *>          &additional_sbs,
                        const Graphics::SBs::LocalParamSB                                &local_param,
                        const ContextSetupFunction                                       &prerender_predicate,
                        const ContextSetupFunction                                       &postrender_predicate,
                        const std::unordered_map<std::string_view, ContextSetupFunction> &prerender_predicates,
                        const std::unordered_map<std::string_view, ContextSetupFunction> &postrender_predicates );

        void RecordUsedTexture( const IGraphicContext *context,
                                              IGraphicAPI                       &gi,
                                              const Resources::Texture               *tex );

    public:
        void PreRun( const RenderMap*         render_map,
                     const size_t             render_map_count,
                     const ObjectPredication& predication ) override;

    private:
        SpinLockTicket m_gi_ticket_;
        SpinLockTicket m_local_param_pool_ticket_;
        SpinLockTicket m_instance_pool_ticket_;
        SpinLockTicket m_texture_record_ticket_;

        StructuredBufferMemoryPool<Graphics::SBs::LocalParamSB> m_local_param_pool_{};
        StructuredBufferMemoryPool<Graphics::SBs::InstanceSB>   m_instance_pool_{};
        StructuredBufferMemoryPool<Graphics::SBs::VisibleSB>    m_visible_pool_{}; // advanced with m_instance_pool_
        tbb::concurrent_vector<Unique<IHeapBase>>         m_heaps_{};
        std::vector<const Resources::Texture *>                 m_used_shader_textures_{};

        Resources::Shader*  m_light_pass_shader_raw_{};
        Resources::Texture* m_deferred_render_targets_raw_[ g_deferred_count ]{};
        Resources::Texture* m_deferred_depth_raw_{};

    };

    struct ENGINE_DEFERREDRENDERPASSTASK_API DeferredRenderPassTaskFactory : public RenderPassTaskFactory<DeferredRenderPassTask>
    {
        void SetTexture( const Weak<Resources::Texture2D>& tex, const size_t slot );
        void SetDepthStencil( const Weak<Resources::Texture2D>& tex );
        void SetLightShader( const Weak<Resources::Shader>& shader );
        
        RenderPassTask* New() override;

    private:
        Strong<Resources::Shader> m_light_pass_shader_{};
        Strong<Resources::Texture2D> m_deferred_render_targets_[ g_deferred_count ]{};
        Strong<Resources::Texture2D> m_deferred_depth_{};
    };
}