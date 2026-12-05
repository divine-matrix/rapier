
# Sabre Game Engine
Project devlogs are on [my youtube channel](https://www.youtube.com/@divinematrix4z).  

---
Sabre is a custom game engine designed by me. This is my first project using OpenGL for rendering, and a data-oriented design architecture. It is currently in the beta design stage, where I currently only have basic rendering implemented, and am working on implementing other things.  
## Changelog
### Version 1.5 - TextureRect
The `TextureRect` system is now complete. It batch renders everything and the handle system works. The `Transform` component also now works, with compatibility with `TextureRect`.
### Version 1.6 - WindowSystem
Excitingly, as of v1.6, you can now use Sabre without any rendering glue code, on its own entirely. All of the initialisation code is self contained, although I am not happy with the structure of it yet. I am considering having the `Init` function return a window, but more on that in future updates.
## Roadmap
> A roadmap video and diagram will be coming out on my youtube channel.  

_v1.5 - (finished) Finish implementing TextureRect, and TextureRectSystem._  
_v1.6 - (finished) Update and refactor the original window system, to integrate with OpenGl._  
**v1.7 - (current) Create Path2D component, and make rendering work, with Path2DSystem.**  
v1.8 - Work on image loading, and try to implement a Sprite2D object.  
v1.9 - Create a Custom shader mode for TextureRect, probably will be called ShaderRect
