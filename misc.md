- setup glfw + glad for context/window creation and basic shader pipeline
- set an hello triangle working

- assimp to import format and assests

- mesh (vertices, uvs, normal) the skeletons(bone hierarchy) and skimming weight for jiggle physics

- skeletal animation/ skimming
- implement linear blend skinning(standard gpu skinning, pass bone matices to the vertex shader, each vertex has bone indices + weight)

- get the basic idle/rest pose skimmed correctly before adding dynamics - this is the hardest part than the physics

- the actual physics
- mass spring damper per bone: attach virtual point mass to the top of the relevant bones, connected to the bone true position

- compute target posiotn from the skeletal animation 
- applying spring fore pulling the jiggle point toward the target, plus damping, plus gravity/inertia from the parent bone velocity

- integrate the semi-implicit euler or verlet integration

- feed that into the bones local rotation/translation before skinning 

- verlet based chains: treat each jiggle bones as the particle constrained by distance constraints to its parent - simpler and more stable than spring mass, used a lot in hair/cloth (jakobian's advanced character physics)

- tuning
- parameter stiffness, damping, max angle/displacement clamp (to stop flying off) and how much of the parent bone's angular velocity gets inherited most of the feel is in clamping + damping tuning

## plan (revised: physics on primitives before skinning)

- why: a jiggle bug on a mesh is hard to see, a bug on a dot is obvious. skinning comes after.

- architecture
  - sim/ : plain c++, no gl includes. spring, verlet particle, chain, sphere collider
  - debug_draw : draws points/lines from sim state
  - main.cpp : glfw window, input, fixed timestep (1/60s accumulator)

- milestones
  1. 1d spring: one point follows mouse-controlled anchor, damping tweakable, draw with GL_POINTS
  2. verlet chain: 10-20 points, distance constraints to parent, draw with GL_LINE_STRIP (the ponytail)
  3. gravity + sphere collider (push points out of the sphere)
  4. 3d chain: same code with vec3, anchored to a moving point
  5. assimp + skinning: rest pose correct against the model
  6. attach chains to real bones: apply sim result as a rotation offset on top of the animated pose, not a replacement

- notes
  - keep physics in pure c++ so it can be tested without a window
  - chest, hair, skirt all use the same chain code
  - VRM (glTF-based anime format): VRM 1.0 stores spring-bone params (stiffness, gravityPower, dragForce, hitRadius) in the VRMC_springBone extension. read those instead of guessing. assimp may skip the extension, so parse the json yourself.


