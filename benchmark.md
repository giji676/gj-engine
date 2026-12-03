# 0.0
+----------------------------------+----------+----------+----------+--------+
| Scope                            | Current  | Average  | Max      | Calls  |
+----------------------------------+----------+----------+----------+--------+
| Engine::run                      |  642.506 |  584.368 |  764.491 |      1 |
| Raycasting::castRay              |  624.979 |  515.926 |  746.884 |      1 |
| MeshBVH::intersectBVH            |  624.184 |  515.119 |  746.092 |    500 |
| MeshBVH::intersectAABB           |  268.095 |  228.480 |  324.734 | 195410 |
| CPU idle                         |   14.323 |   51.668 |   89.963 |      1 |
| TriangleIntersection             |   35.797 |   22.491 |   41.129 |  25478 |
| Engine::endFrame                 |    0.222 |    2.155 |    4.089 |      1 |
| Renderer::render                 |    0.778 |    1.476 |    2.227 |      1 |
| Renderer::main                   |    0.358 |    1.089 |    1.847 |      1 |
| Renderer::build_buffers          |    0.276 |    1.012 |    1.764 |      1 |
| Renderer::upload_transforms      |    0.072 |    0.767 |    1.485 |      1 |
| Renderer::sort                   |    0.414 |    0.382 |    0.569 |      1 |
| Renderer::upload_commands        |    0.085 |    0.119 |    0.152 |      1 |
| Renderer::build_arrays           |    0.113 |    0.092 |    0.222 |      1 |
| Renderer::draw                   |    0.077 |    0.072 |    0.098 |      1 |
| Game::render                     |    0.011 |    0.013 |    0.026 |      1 |
| Renderer::material_change        |    0.009 |    0.009 |    0.017 |      1 |
| Game::update                     |    0.009 |    0.006 |    0.017 |      1 |
| DebugRenderer::render            |    0.007 |    0.005 |    0.016 |      1 |
| Renderer::multi_draw             |    0.003 |    0.003 |    0.013 |      1 |
| Renderer::shader_change          |    0.003 |    0.002 |    0.004 |      1 |
| Engine::editor.update            |    0.003 |    0.002 |    0.005 |      1 |
+-----------------------------------+----------+----------+----------+--------+
