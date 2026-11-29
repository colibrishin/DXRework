#pragma once
#include "MathExtension.hpp"

#include "TypeLibrary.h"

namespace Engine
{
    inline void __vectorcall EvalImpulse(
        const Vector3&    pos1, const Vector3&         pos2, const Vector3& point,
        float             penetration, const Vector3&  normal, float        invm1,
        float             invm2, const Vector3&        rv1, const Vector3&  rv2,
        const Vector3&    vel1, const Vector3&         vel2,
        const XMFLOAT3X3& inertiaT1, const XMFLOAT3X3& inertiaT2,
        Vector3&          linear1, Vector3&            linear2, Vector3& angular1,
        Vector3&          angular2, Vector3&           penetrationA,
        Vector3&          penetrationB
    )
    {
        const float total_mass = invm1 + invm2;

        const float penetration1 = (penetration * (invm1 / total_mass));
        const float penetration2 = (penetration * (invm2 / total_mass));

        penetrationA = -normal * penetration1;
        penetrationB = normal * penetration2;

        const Vector3 rel1 = point - pos1;
        const Vector3 rel2 = point - pos2;

        const Vector3 angVel1 = rv1.Cross(rel1);
        const Vector3 angVel2 = rv2.Cross(rel2);

        const Vector3 sumVel1 = vel1 + angVel1;
        const Vector3 sumVel2 = vel2 + angVel2;

        const Vector3 contact_vel = sumVel2 - sumVel1;

        const float impulse_force = contact_vel.Dot(normal);

        // Bodies already moving apart get no impulse (only the penetration is resolved); an impulse here would
        // pull them back together, e.g. cancel a jump that starts in contact with the ground.
        if (impulse_force > 0.f)
        {
            linear1  = vel1;
            linear2  = vel2;
            angular1 = rv1;
            angular2 = rv2;
            return;
        }

        const Vector3 inertia1 =
                (MathExtension::XMTensorCross(inertiaT1, rel1.Cross(normal)).Cross(rel1));
        const Vector3 inertia2 =
                (MathExtension::XMTensorCross(inertiaT2, rel2.Cross(normal)).Cross(rel2));

        const float angular_impulse = (inertia1 + inertia2).Dot(normal);

        const float j = (-(1.0f + CFG_RESTITUTION_COEFFICIENT) * impulse_force) / (total_mass + angular_impulse);

        const Vector3 impulse = normal * j;

        // The impulse changes the velocities (scaled by inverse mass and inertia); it does not replace them.
        // Replacing them dropped the tangential velocity on every contact and divided by the inverse mass.
        linear1 = vel1 - impulse * invm1;
        linear2 = vel2 + impulse * invm2;

        angular1 = rv1 + MathExtension::XMTensorCross(inertiaT1, rel1.Cross(-impulse));
        angular2 = rv2 + MathExtension::XMTensorCross(inertiaT2, rel2.Cross(impulse));
    }
}
