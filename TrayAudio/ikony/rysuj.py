from PIL import Image,ImageDraw,ImageFont
import math
names=['Dwie fale','Jedna fala','Kontur','Bez fal','Megafon','Kolumna','Stereo','Membrana','Soundbar','Monitor']
mint='#30E8AE'
gray='#B6BFCD'
def icon(i,size,c):
 s=16
 m=Image.new('L',(32*s,32*s))
 d=ImageDraw.Draw(m)
 def box(x,y,w,h,r=0,f=255):d.rounded_rectangle((x*s,y*s,(x+w)*s-1,(y+h)*s-1),r*s,f)
 def dot(x,y,r,f=255):d.ellipse(((x-r)*s,(y-r)*s,(x+r)*s-1,(y+r)*s-1),f)
 def poly(*p,f=255):d.polygon([round(a*s) for a in p],f)
 def arc(x,y,r,a,b,width):
  for j in range(160):
   t=math.radians(a+(b-a)*j/159)
   dot(x+r*math.cos(t),y+r*math.sin(t),width/2)
 if i==1:
  poly(1,11,7,11,16,3,16,29,7,21,1,21)
  for r in (6.5,13):arc(16,16,r,-44,44,3)
 if i==2:
  box(2,10,6,12,1.5)
  poly(10,10,19,3,19,29,10,22)
  arc(17,16,11,-40,40,4)
 if i==3:
  poly(1,10,7,10,17,2,17,30,7,22,1,22)
  poly(4,13,8,13,14,8,14,24,8,19,4,19,f=0)
  for r in (7,13):arc(16,16,r,-42,42,2.5)
 if i==4:
  box(4,10,11,12,2)
  poly(12,10,25,2,25,30,12,22)
  box(24,2,3,28,1.5)
 if i==5:
  box(2,10,7,10,2)
  poly(10,10,24,4,24,26,10,20)
  box(22,3,3,24,1.5)
  box(27,11,4,8,2)
  poly(6,21,12,21,15,29,9,29)
 if i==6:
  box(5,1,22,30,3)
  dot(16,7,3,0);dot(16,20,7.5,0);dot(16,20,3.8)
 if i==7:
  for x in (1,17):
   box(x,4,14,24,2)
   dot(x+7,10,2.3,0);dot(x+7,20,5,0);dot(x+7,20,2)
 if i==8:
  for r,f in [(15,255),(12,0),(10,255),(6,0),(3,255)]:dot(16,16,r,f)
 if i==9:
  box(0,12,32,14,4)
  for x in (7,25):dot(x,19,4,0)
  box(13,18,6,2,1,0)
  for x,h in ((9,4),(15,8),(21,4)):box(x,10-h,3,h,1.5)
 if i==10:
  box(1,3,30,21,3);box(4,6,24,15,1,0)
  box(13,23,6,4);box(8,27,16,3,1)
  poly(9,11,12,11,17,8,17,19,12,16,9,16)
  arc(16,13.5,6,-36,36,2.4)
 out=Image.new('RGBA',(size,size),c)
 out.putalpha(m.resize((size,size),Image.Resampling.LANCZOS))
 return out
im=Image.new('RGB',(1120,700),'#101318')
dr=ImageDraw.Draw(im)
def label(x,y,t,z,col='white',bold=False,anchor='lm'):
 ft=ImageFont.truetype('C:/Windows/Fonts/segoeui'+('b' if bold else '')+'.ttf',z)
 dr.text((x,y),t,font=ft,fill=col,anchor=anchor)
label(38,33,'TRAYAUDIO    /    IKONY WYJŚCIA AUDIO',14,mint,True)
label(36,78,'Wybierz ikonę głośnika',34,'#F4F7FA',True)
for x,col,t in [(773,mint,'Aktywne'),(923,gray,'Nieaktywne')]:
 dr.ellipse((x,73,x+10,83),col);label(x+19,77,t,17,gray)
for i,n in enumerate(names,1):
 x=36+(i-1)%5*212;y=125+(i-1)//5*254
 dr.rounded_rectangle((x,y,x+199,y+240),17,'#1C212A',outline='#303742')
 label(x+16,y+22,f'{i:02}',16,mint,True)
 for size,col,dx,dy in [(80,mint,60,44),(16,mint,70,199),(16,gray,114,199)]:
  a=icon(i,size,col);im.paste(a,(x+dx,y+dy),a)
 label(x+100,y+151,n,19,'#F2F5FB',True,'mm')
 dr.line((x+18,y+179,x+181,y+179),'#353C47')
 a=icon(i,128,mint)
 a.save(f'{i:02}.ico',sizes=[(k,k) for k in (16,20,24,32,48,64,128)])
label(37,661,'Pod każdą ikoną znajdziesz oba stany w rozmiarze 16 × 16 px. Otwórz obraz w skali 100%, aby ocenić szczegóły.',16,gray)
im.save('zestawienie.png')
