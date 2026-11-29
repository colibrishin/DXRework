#include <gtest/gtest.h>

// Impulse.hpp takes the restitution from PhysicsManager's build defines; CoreTests does not link PhysicsManager.
#ifndef CFG_RESTITUTION_COEFFICIENT
#define CFG_RESTITUTION_COEFFICIENT 0.666f
#endif
#include "../../../Source/Runtime/PhysicsManager/Public/Impulse.hpp"

using namespace Engine;

namespace
{
    constexpr float e = CFG_RESTITUTION_COEFFICIENT;

    struct ImpulseResult
    {
        Vector3 linear1, linear2, angular1, angular2, pen1, pen2;
    };

    // Contact at the centre of body 1 (no lever arm, so no angular part); the normal points from body 1 to body 2.
    ImpulseResult Eval(const Vector3& vel1, const Vector3& vel2, const Vector3& normal, const float invm1, const float invm2, const float penetration = 0.1f)
    {
        ImpulseResult r;
        const XMFLOAT3X3 no_inertia{};
        EvalImpulse( Vector3::Zero, normal, Vector3::Zero, penetration, normal, invm1, invm2, Vector3::Zero, Vector3::Zero,
                     vel1, vel2, no_inertia, no_inertia, r.linear1, r.linear2, r.angular1, r.angular2, r.pen1, r.pen2 );
        return r;
    }

    void ExpectNear(const Vector3& actual, const Vector3& expected)
    {
        EXPECT_NEAR( actual.x, expected.x, 1e-5f );
        EXPECT_NEAR( actual.y, expected.y, 1e-5f );
        EXPECT_NEAR( actual.z, expected.z, 1e-5f );
    }
}

// A body landing on a fixed floor keeps its sliding speed and bounces back with the restitution.
TEST( Impulse, LandingKeepsTangentialVelocity )
{
    const auto r = Eval( { 2.f, -3.f, 0.f }, Vector3::Zero, Vector3::Down, 1.f, 0.f );
    ExpectNear( r.linear1, { 2.f, 3.f * e, 0.f } );
    ExpectNear( r.linear2, Vector3::Zero );
}

// A fixed body (inverse mass 0) takes no part of the penetration correction.
TEST( Impulse, FixedBodyTakesNoPenetration )
{
    const auto r = Eval( { 0.f, -1.f, 0.f }, Vector3::Zero, Vector3::Down, 1.f, 0.f, 0.25f );
    ExpectNear( r.pen1, { 0.f, 0.25f, 0.f } );
    ExpectNear( r.pen2, Vector3::Zero );
}

// Equal masses meeting head on: the impulse scales with the inverse mass and momentum is kept.
TEST( Impulse, HeadOnEqualMassesKeepMomentum )
{
    const auto r = Eval( { 1.f, 0.f, 0.f }, { -1.f, 0.f, 0.f }, { 1.f, 0.f, 0.f }, 1.f, 1.f );
    ExpectNear( r.linear1, { -e, 0.f, 0.f } );
    ExpectNear( r.linear2, { e, 0.f, 0.f } );
}

// Heavier body (mass 2) against a light one (mass 1): the velocity change is impulse * inverse mass.
TEST( Impulse, VelocityChangeScalesWithInverseMass )
{
    const auto r = Eval( { 1.f, 0.f, 0.f }, Vector3::Zero, { 1.f, 0.f, 0.f }, 0.5f, 1.f );
    const float j = ( 1.f + e ) * 1.f / 1.5f;
    ExpectNear( r.linear1, { 1.f - j * 0.5f, 0.f, 0.f } );
    ExpectNear( r.linear2, { j, 0.f, 0.f } );
}

// Bodies already moving apart (e.g. a jump starting on the floor) are not pulled back together.
TEST( Impulse, SeparatingContactKeepsVelocities )
{
    const auto r = Eval( { 0.5f, 4.f, 0.f }, Vector3::Zero, Vector3::Down, 1.f, 0.f );
    ExpectNear( r.linear1, { 0.5f, 4.f, 0.f } );
    ExpectNear( r.linear2, Vector3::Zero );
}
