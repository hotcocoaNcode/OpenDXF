# OpenDXF
> *exactly what it says on the tin*

You ever have that moment as a programmer where you realize 
the software you need for something doesn't yet exist, 
but you can make it?

Well, the other day I tried to export my fin shape from OpenRocket.
I needed to get the PDF into a DXF format to send to someone I know
(who has a laser cutter). 

Converting from PDF to DXF was the easy part,
I just threw it through an online converter. The hard part was getting
the DXF formatted how he wanted it. Turns out when OpenRocket exports
fins with through the wall tabs, it likes to put a line between the
fin and the tab. This is a problem because it means putting that file
directly through a laser cutter will just cut off the tab.

I couldn't find *any* free software to edit DXF files. I was told by
another person I know that Inkscape has support for them in theory,
but I couldn't get it to work. I ended up just sending it to my machining
friend as a PDF because I know he has the full Autodesk suite, but
the whole ordeal got me thinking; **Why isn't there any free lightweight purpose-built DXF editor?**

The answer? Well, Autodesk is why but that's not important because, uh, catchphrase. Or something.
There is an editor now I guess, despite the fact that it kinda sucks.

`cmake -B build && cmake --build build` send it and have fun. 
and if it's your first time compiling this `-GNinja` maybe too. not explicitly necessary but the dxf library is not terribly small

###### obligatory llm disclosure: although most of my projects do not use any generated code, i used `pi` with Qwen 3.6 35B A3B running locally to finish this project up. it's been sitting on the backburner and i couldnt find the motivation to spend time writing the whole thing myself, but i needed to edit another dxf file and bit the bullet. spent a day over break just getting it all working and usable, the code quality is probably sloppish, `interface.cpp` is kind of a monofile but that's my fault and not the llm's. all of `rw.cpp` was llm-assisted, mainly because jesus the dxf spec is annoying and i also don't like the way the library works and it's not how i would have done it but WHATEVER yeah. do be aware that this project is, although human interpretable, probably pretty mid, and if you want to contribute i'm sorry in advance
