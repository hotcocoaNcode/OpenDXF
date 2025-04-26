# OpenDXF
> *Exactly what it says on the tin*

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
the whole ordeal got me thinking; **Why isn't there any free DXF editor?**

The answer? There is now.