#pragma once
#include "IModule.h"
#include "InstanceSBAllocator.h"
#include "RenderInstanceTask.h"
#include "Scene.h"

#include "ModelRendererRenderTask.generated.h"

namespace Engine
{
    ECLASS(module)
    struct ModelRendererRenderInstanceTaskModule : public IModule
    {
        GENERATE_BODY
        bool InitializeImpl() override;
        bool ShutdownImpl() override;
	    bool DynamicLoadable() override;
    };

    struct ModelRendererRenderInstanceTask : public RenderInstanceTask 
    {
        ModelRendererRenderInstanceTask();
        ~ModelRendererRenderInstanceTask();

        INLINE_COMPILE_TIME_TYPENAME(ModelRendererRenderInstanceTask)
        void Run(
            Scene const* scene,
            RenderMap*   render_map,
            const size_t       map_size) override;

		void Cleanup(RenderMap* render_map, const size_t map_size) override;
        void Release(RenderMap* render_map, const size_t map_size) override;

        struct ProxyTable;

        // Takes count instance buffers under one lock (a thread keeps them as spares).
        void GetInstances( size_t count, aligned_vector<Graphics::SBs::InstanceSB*>& out );

    private:
        Graphics::SBs::InstanceSB* GetInstanceLocked(); // under m_instance_ticket_

        void                       RunProxies( const Scene& scene, RenderMap* render_map, size_t map_size );
        void                       ClearProxies( RenderMap* render_map, size_t map_size );
        void                       ApplyDesired( RenderMap* render_map, void* desired ); // ProxyTable::Desired
        uint32_t                   TakeBuffer(); // index into m_instance_generated_
        void                       UploadInstances();

    public:
        SpinLockTicket m_instance_ticket_;
        aligned_vector<Graphics::SBs::InstanceSB*> m_instance_generated_;
        size_t m_allocation_count_{};
        size_t m_used_count_{};

    private:
        bool                        m_legacy_ = false;
        bool                        m_keep_gpu_ = false; // the proxies' instances also stay in m_gpu_instances_
        bool                        m_check_gpu_ = false; // KOLIBRI_INSTANCE_CHECK: compare m_gpu_instances_ with the CPU
        std::unique_ptr<ProxyTable> m_proxy_;
        StructuredBufferTypeProxy<Graphics::SBs::InstanceSB> m_gpu_instances_; // element i: m_instance_generated_[ i ]
    };
}