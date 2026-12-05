# **Derranged RHI**

![Preview](.github/images/preview.png)

### Brief description: 

> **Derranged-RHI** is rendering hardware interface created to make
> friends from Vulkan and DX12. But the most improtant is that it is
> completely AI free. Each character were written by my hand, and all
> info were recieved by human written articles (I hope so, I tried to filter them).
> It`s supports both Windows and Linux platforms.

### Before:

In past I had project called Mad-RHI, but I was not satisfied with
that kind of programming and learning, where instead of doing like
in good past days, you asking info from AI. So you dont really remember
what you have learned because you got to much info, while in past
you would spend more time for learning one thing and it would best lay
on your mind. So I decided to create this project to improove my skills
and feel again how it used to be. Also I think its might be not the quickest
way of learning things, but its the best way to really learn them for long time.

### Renderer:

At first I just wanted to create only RHI with couple of tests.
But I decided to make this project to show me as Render Developer.
So now it also contains Renderer.

### Features:

Here I list all features that Renderer currently have

- Shaders: (Vertex, Fragment, Geometry, Compute)
- Terrain: (Heightmap terrain rendering)
- Skybox
- Normal Mapping
- Light (Directional)
- Render Graph (Auto Barriers, Pass execution)
- Debug:
  - Tangents, Bitangents, Normals with Geometry Shader
  - Normals with Geometry Shader
  - Normals from Normal map with Geometry Shader
- HDR (with exposure)
- Gamma

That`s only Renderer features, I see no reason to list all
RHI feature beecause its all better to show on practise