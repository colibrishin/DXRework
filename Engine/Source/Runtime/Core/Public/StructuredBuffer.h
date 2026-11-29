#pragma once
#include "TypeLibrary.h"

// Static structured buffer type, this should be added to every structured buffer
#define SB_T(enum_val) static constexpr Engine::eSBType sbtype = enum_val;
#define CLIENT_SB_T(enum_val) static constexpr Engine::eClientSBType csbtype = enum_val;

// Static structured buffer UAV type, this should be added to every structured buffer UAV
#define CLIENT_SB_UAV_T(enum_val) static constexpr Engine::eClientSBUAVType csbuavtype = enum_val;
#define SB_UAV_T(enum_val) static constexpr Engine::eSBUAVType sbuavtype = enum_val;

namespace Engine 
{
	template <typename T>
	struct which_sb
	{
		static constexpr eSBType value = T::sbtype;
	};

	template <typename T>
	struct which_client_sb
	{
		static constexpr eClientSBType value = T::csbtype;
	};

	template <typename T>
	struct which_sb_uav
	{
		static constexpr eSBUAVType value = T::sbuavtype;
	};

	template <typename T>
	struct which_client_sb_uav
	{
		static constexpr eClientSBUAVType value = T::csbuavtype;
	};

	template <typename T, typename = void>
	struct is_uav_sb : std::false_type {};

	template <typename T>
	struct is_uav_sb<T, std::void_t<decltype(T::sbuavtype == true)>> : std::true_type {};

	template <typename T, typename = void>
	struct is_client_uav_sb : std::false_type {};

	template <typename T>
	struct is_client_uav_sb<T, std::void_t<decltype(T::csbuavtype == true)>> : std::true_type {};

	template <typename T, typename = void>
	struct is_sb : std::false_type {};

	template <typename T>
	struct is_sb<T, std::void_t<decltype(T::sbtype == true)>> : std::true_type {};

	template <typename T, typename = void>
	struct is_client_sb : std::false_type {};

	template <typename T>
	struct is_client_sb<T, std::void_t<decltype(T::csbtype == true)>> : std::true_type {};

	namespace Graphics::SBs 
	{
        struct ENGINE_CORE_API LightSB
        {
            SB_T( SB_TYPE_LIGHT )

            Matrix         world;
            Color          color;
            OffsetT<int>   type;
            OffsetT<float> range;
            OffsetT<float> radius;
        };

		struct ENGINE_CORE_API LocalParamSB : public ParamBase
		{
			SB_T(SB_TYPE_LOCAL_PARAM)
		};

		struct ENGINE_CORE_API InstanceSB : public ParamBase
		{
			SB_T(SB_TYPE_INSTANCE)
			SB_UAV_T(SB_TYPE_UAV_INSTANCE)

			void SetTextureSlot(const UINT offset, const int slot_id)
			{
				assert(offset < g_max_texture_per_material);
				assert(slot_id < BIND_SLOT_TEXARR);
                SetParam<int>( 10 + offset, slot_id );
                SetParam<int>( 10 + g_max_texture_per_material + offset, true );
			}
		};

		// One row of a raster batch's visible list (bufVisible): which instance the draw's instance reads and the material
		// texture slots the batch bound for it. The shaders read the slots here, not from the instance.
		struct ENGINE_CORE_API VisibleSB
		{
			SB_T( static_cast<eSBType>( g_visible_list_slot ) )

			uint32_t instance = 0; // bits 0-23: index into bufInstance; bit 24 + n: texture n enabled
			uint32_t slots    = 0; // bits 4n..4n+3: bind slot of texture n

			VisibleSB() = default;

			VisibleSB( const InstanceSB& sb, const uint32_t index )
				: instance( index )
			{
				static_assert( g_max_texture_per_material <= 8 && BIND_SLOT_TEXARR - BIND_SLOT_TEX <= 16, "a row packs 8 slots of 4 bits" );
				assert( index < ( 1u << 24 ) );
				for ( UINT n = 0; n < g_max_texture_per_material; ++n )
				{
					const int slot   = sb.GetParam<int>( 10 + n );
					const int enable = sb.GetParam<int>( 10 + g_max_texture_per_material + n );
					// What SetTextureSlot writes (and materials serialize): packing keeps exactly these.
					assert( enable == 0 || enable == 1 );
					assert( enable == 0 || ( slot >= 0 && slot < 16 ) );
					instance |= static_cast<uint32_t>( enable != 0 ) << ( 24 + n );
					slots |= ( static_cast<uint32_t>( slot ) & 0xF ) << ( 4 * n );
				}
			}
		};
	}
}