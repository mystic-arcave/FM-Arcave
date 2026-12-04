import sys
from PIL import Image
out=sys.argv[1]; k=int(sys.argv[2]); fs=sys.argv[3:]
ims=[Image.open(f).convert('RGB') for f in fs]
w,h=ims[0].size
sheet=Image.new('RGB',((w*k+6)*len(ims),h*k),(40,40,48))
for i,im in enumerate(ims): sheet.paste(im.resize((w*k,h*k),Image.NEAREST),(i*(w*k+6),0))
sheet.save(out)
