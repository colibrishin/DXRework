#include "AtlasAnimationTexture.h"

#include "AtlasAnimation.h"
#include "Texture2D.h"
#include "ResourceManager.h"

namespace Engine::Resources
{
	AtlasAnimationTexture::AtlasAnimationTexture(
		const std::filesystem::path& path,
		const std::vector<Strong<AtlasAnimation>>& animations,
		const std::vector<Strong<Texture2D>>& atlases
	)
		: Texture3D(path, {}),
		  m_animations_(animations),
		  m_atlases_(atlases) 
	{
		// Sort atlases by order of name
		std::ranges::sort
		(
			m_atlases_,
			[](const Strong<Texture2D>& a, const Strong<Texture2D>& b)
			{
				return a->GetName() < b->GetName();
			}
		);
	}

	void AtlasAnimationTexture::PreUpdate(const float dt) {}

	void AtlasAnimationTexture::Update(const float dt) {}

	void AtlasAnimationTexture::FixedUpdate(const float dt) {}

	void AtlasAnimationTexture::PostUpdate(const float dt) {}

	void AtlasAnimationTexture::OnSerialized()
	{
		Texture3D::OnSerialized();
	}

	void AtlasAnimationTexture::OnDeserialized()
	{
		Texture3D::OnDeserialized();

		for (const Strong<AtlasAnimation>& animation : m_animations_)
		{
			Managers::ResourceManager::GetInstance().AddResource(animation);
		}
	}

	Weak<AtlasAnimation> AtlasAnimationTexture::GetAnimation(const size_t idx) const
	{
		if (m_animations_.size() > idx)
		{
			return m_animations_[idx];
		}

		return {};
	}

	void AtlasAnimationTexture::Load_INTERNAL()
	{
		if (m_atlases_.size() > std::numeric_limits<UINT16>::max())
		{
			OutputDebugStringW(L"Warning: atlas textures are given more than limit 65535\n");
		}

		const UINT16 num_atlases = static_cast<UINT16>(m_atlases_.size());

		// Build the atlas from textures if no path is provided. (assuming that this has not been serialized before)
		if (GetPath().empty())
		{
			UINT64 width  = 0;
			UINT   height = 0;
			// The slices are filled by texture-to-texture copies, which need the same format family as the sources.
			// Image loaders pick the format (PNG loads as BGRA), so take it from the first atlas.
			eFormat format = TEX_FORMAT_R8G8B8A8_UNORM;

			// Find the largest atlas to set the 3D texture dimensions.
			for (UINT16 i = 0; i < num_atlases; ++i)
			{
				m_atlases_[i]->Load();
				width  = std::max(width, m_atlases_[i]->GetWidth());
				height = std::max(height, m_atlases_[i]->GetHeight());

				if (i == 0)
				{
					format = m_atlases_[i]->GetPrimitiveTexture()->GetDescription().Format;
				}
			}

			GenericTextureDescription new_desc =
			{
				.Dimension = TEX_TYPE_3D,
				.Alignment = 0,
				.Width = width,
				.Height = height,
				.DepthOrArraySize = num_atlases,
				.Format = format,
				.Flags = RESOURCE_FLAG_NONE,
				.MipsLevel = 1,
				.Layout = TEX_LAYOUT_UNKNOWN,
				.SampleDesc = {1, 0}
			};

			UpdateDescription(new_desc);
		}

		Texture3D::Load_INTERNAL();
	}

	void AtlasAnimationTexture::Map()
	{
		// See DepthOrArraySize for type.
		const UINT16 num_atlases = static_cast<UINT16>(m_atlases_.size());
		ITexture* atlas_tex = GetPrimitiveTexture();

		if (GetPath().empty())
		{
			// Merge all the atlases into the 3D texture.
			// Keep the atlases dimensions, progress from left to right, top to bottom
			// for matching with xml data.
			for (UINT16 i = 0; i < num_atlases; ++i)
			{
				if (m_atlases_[i]->GetPrimitiveTexture()->GetDescription().Format != GetDescription().Format)
				{
					OutputDebugStringW(L"Warning: atlas texture format differs from the first atlas; slice left empty\n");
					continue;
				}

				atlas_tex->Map(
					m_atlases_[i]->GetPrimitiveTexture(),
					m_atlases_[i]->GetWidth(),
					m_atlases_[i]->GetHeight(),
					1,
					0,
					0,
					i);
			}
		}
	}
}
