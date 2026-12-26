<div align="center">

<img src="docs/images/mfilm.png" width="112" alt="M-Film">

# M-Film

**เปลี่ยนกล้อง Canon ของคุณให้ถ่ายเหมือนกล้องฟิล์ม**

หน้าจอแบบกล้องฟิล์มสำหรับกล้อง Canon ที่ลง Magic Lantern ได้<br>
เลือกม้วนจากชั้นวางฟิล์ม 89 แบบ ถ่ายโดยไม่เห็นภาพบนจอ แล้วล้างฟิล์มทั้งม้วน ในกล้องเองหรือบนคอมด้วย **Darkrooms**<br>
ส่วนในกล้องใช้ฟรีและเปิดซอร์สสำหรับทุกคน

[![ดาวน์โหลด](https://img.shields.io/badge/%E0%B8%94%E0%B8%B2%E0%B8%A7%E0%B8%99%E0%B9%8C%E0%B9%82%E0%B8%AB%E0%B8%A5%E0%B8%94-eca834?style=for-the-badge)](dist/mfilm-6d2-111-0.3.0_BETA.zip)
[![เลี้ยงกาแฟผู้พัฒนา](https://img.shields.io/badge/%E0%B9%80%E0%B8%A5%E0%B8%B5%E0%B9%89%E0%B8%A2%E0%B8%87%E0%B8%81%E0%B8%B2%E0%B9%81%E0%B8%9F%E0%B8%9C%E0%B8%B9%E0%B9%89%E0%B8%9E%E0%B8%B1%E0%B8%92%E0%B8%99%E0%B8%B2-ffdd00?style=for-the-badge&logo=buymeacoffee&logoColor=black)](https://buy.stripe.com/7sY14p8d93QE5Ny5M58so02)

[![License GPL-2.0](https://img.shields.io/badge/license-GPL--2.0-3b352f)](LICENSE)
[![Cameras](https://img.shields.io/badge/cameras-14%20work%20%C2%B7%202%20with%20a%20problem%20%C2%B7%203%20in%20testing-3b352f)](#กล้องที่รองรับ)
[![Films](https://img.shields.io/badge/films-89-3b352f)](FILMS.md)

[![Instagram](https://img.shields.io/badge/Instagram-%40mfilm.official-3b352f?logo=instagram&logoColor=white)](https://www.instagram.com/mfilm.official/)
[![Threads](https://img.shields.io/badge/Threads-%40mfilm.official-3b352f?logo=threads&logoColor=white)](https://www.threads.com/@mfilm.official)
[![X](https://img.shields.io/badge/X-%40mfilm__official-3b352f?logo=x&logoColor=white)](https://x.com/mfilm_official)

[English](README.md) · **ภาษาไทย** · [ฟิล์ม](#ฟิล์ม-89-แบบ) · [กล้องที่รองรับ](#กล้องที่รองรับ) · [Darkrooms](#ล้างบนคอม-darkrooms) · [คำถามที่พบบ่อย](#คำถามที่พบบ่อย-faq) · [คู่มือในกล้อง](docs/MANUAL.th.md) · [ทำต่อยอด](PORTING.md)

<br>

<img src="ml-dev/filmos/preview/shelf.gif" alt="ชั้นวางฟิล์มในกล้อง" width="720">

</div>

---

## กล้องฟิล์ม อยู่ในกล้องของคุณ

M-Film เปลี่ยนเมนูของกล้องเป็นหน้าจอกล้องฟิล์มที่วาดขึ้นใหม่ทั้งหมด โดยมี Magic Lantern ทำงานอยู่ข้างใต้
ถ่ายแล้วไม่มีภาพขึ้นบนจอ และย้อนดูรูปไม่ได้ ถ่ายให้ครบม้วนก่อน แล้วล้างฟิล์มถึงจะได้เห็นว่าได้รูปอะไรมาบ้าง

<table>
<tr>
<td width="50%"><img src="ml-dev/filmos/preview/shelf.png" alt="ชั้นวางฟิล์ม"></td>
<td width="50%"><img src="ml-dev/filmos/preview/roll.png" alt="ม้วนฟิล์ม"></td>
</tr>
<tr>
<td><b>ใส่ฟิล์ม</b> ชั้นวางกลักฟิล์มที่หมุนหันเข้าหาคุณ เลือกม้วนแล้วหางฟิล์มจะถูกดึงออกมาจากกลัก</td>
<td><b>นับรูป</b> หน้าปัดนับรูปแบบกล้องฟิล์ม ตั้งแต่ S จนถึงรูปสุดท้ายของม้วน</td>
</tr>
<tr>
<td><img src="ml-dev/filmos/preview/hud.png" alt="HUD ตอนถ่าย"></td>
<td><img src="ml-dev/filmos/preview/developing.png" alt="ล้างฟิล์มในกล้อง"></td>
</tr>
<tr>
<td><b>ถ่าย</b> แบบช่องมองของกล้อง SLR ทับภาพ LiveView: ความเร็วชัตเตอร์ ค่า f และเลขนับรูปเป็นตัวเลขสีแดงแบบ 7 ส่วน กับเข็มวัดแสง อยู่บนแถบเดียวใต้ภาพ</td>
<td><b>ล้างฟิล์มในกล้อง</b> ห้องมืดล้างม้วนที่ถ่ายครบทีละรูป ออกมาเป็นโฟลเดอร์ JPEG บนการ์ด</td>
</tr>
<tr>
<td><img src="ml-dev/filmos/preview/prints-sheet.png" alt="Contact sheet"></td>
<td><img src="ml-dev/filmos/preview/home.png" alt="Home"></td>
</tr>
<tr>
<td><b>ดูรูปที่ล้างแล้ว</b> contact sheet ของทั้งม้วน และดูทีละรูปเต็มจอ</td>
<td><b>Home</b> แทนเมนูของกล้อง: ม้วนที่ใส่อยู่ และทางไปหน้าอื่นๆ</td>
</tr>
</table>

ไฟล์ RAW ยังเก็บไว้ครบทุกรูป ไม่มีอะไรหาย จะเอาม้วนเดิมไปล้างใหม่ด้วยฟิล์มอื่นทีหลังก็ได้

**โฟกัสเลนส์แมนนวล** ใส่ฟิล์มแล้วกล้องจะตั้ง ISO ตามฟิล์ม และ LiveView จะแสดงแสงตามที่รูปจะได้จริง
ถ้าฟิล์มช้า หรือหรี่รูรับแสงของเลนส์แปลงไว้ ภาพอาจมืดจนโฟกัสไม่ได้ ปิด *Settings → Exposure simulation*
แล้ว LiveView จะสว่างพอให้โฟกัสได้ ไม่ว่าค่าแสงจะเป็นเท่าไร (ไม่มีใน 600D, 1100D และ 1300D เพราะ Magic Lantern ตั้งค่านี้ไม่ได้)

### ใหม่ใน 0.3

**0.3.0** คือ Film OS 2 ชั้นฟิล์มและห้องมืดเร็วขึ้น มี 25 ภาษา (*Settings → Language*) และ EOS M ใช้ M-Film Core
เปิดกล้องแล้วเข้า M-Film เลย ไม่มีเมนู Magic Lantern ([มีอะไรใหม่](CHANGELOG.th.md#030))

### ใหม่ใน 0.2

**0.2.8** ชั้นฟิล์มเร็วขึ้น เปลี่ยนชั้นและใส่ฟิล์มเริ่มเร็วขึ้น และกล้องที่ช้าจะหมุนชั้นด้วยกลักแบบวาดเร็ว พอหยุดก็กลับมาคมเท่าเดิม
ล้างฟิล์มที่ค้างเพราะแบตหมดต่อได้ และกด SET วนผ่าน f/22 ได้ในหน้า Manual lens ([มีอะไรใหม่](CHANGELOG.th.md#028))

**0.2.7** ล้างม้วนเดิมใหม่ด้วยค่าที่ตั้งตอนนี้ได้ ล็อก ISO ตามฟิล์มได้ และตัวพิมพ์วันที่บนฟิล์มขาวดำเป็นสีขาว
([มีอะไรใหม่](CHANGELOG.th.md#027))

**0.2.6** ได้ลุคแบบ spektrafilm ฟิล์ม 9 ตัวใช้ค่าแสงของ spektrafilm เอง เพิ่มฟิล์มจาก spektrafilm อีก 11 ตัว
(รวม 79 แบบ มีฟิล์มภาพยนตร์ Vision3 และ Verita) แสงฟุ้งรอบจุดสว่างเหลือแค่จางๆ ทุกฟิล์ม มี FAVORITES บนชั้นฟิล์ม และกลักทุกตัวมีฉลากของฟิล์มนั้น
([มีอะไรใหม่](CHANGELOG.th.md#026))

**0.2.5** กล้องวาดเกรนแบบเดียวกับ Darkrooms ฟิล์มแต่ละตัวมีเม็ดเกรนของตัวเอง รูปจึงจะไม่ตรงกับที่ 0.2.4 เคยล้าง
ไฟล์ RAW ที่เสียหายทำให้ห้องมืดหยุดและบอกสาเหตุแทนการค้าง EOS M2 และ 1200D เพิ่มเข้ามาให้ผู้ทดสอบลอง
และชื่อ zip บอกรุ่นกล้อง เฟิร์มแวร์ และเวอร์ชัน ([มีอะไรใหม่](CHANGELOG.th.md#025))

**0.2.4** ฟิล์ม 9 ตัวได้สีจาก [spektrafilm](docs/spektrafilm.md) ซึ่งสร้างฟิล์มแต่ละตัวจากข้อมูลของผู้ผลิต:
Portra 160, 400 และ 800, Ektar 100, Gold 200, Kodachrome 64, Pro 400H, Velvia 100 และ Provia 100F
Portra 400 กับ Pro 400H เกรนละเอียดขึ้น และ 1300D ไม่ค้างตอนเปิดเครื่องอีก ([มีอะไรใหม่](CHANGELOG.th.md#024))

**0.2.3** เป็นเรื่องสี สำหรับทุกรุ่น ม้วนเดียวกันได้สีเดียวกันทั้งล้างในกล้องและล้างด้วย **Darkrooms**
เพราะทั้งสองล้างด้วยขั้นตอนเดียวกันและอ่านตารางสีชุดเดียวกัน ไฮไลต์ที่ขาวจ้าไม่ติดชมพูอีก และฟิล์มสีทุกตัวเปลี่ยน
รูปจึงจะไม่ตรงกับที่ 0.2.1 เคยล้าง ฟิล์มพิมพ์ภาพยนตร์ 4 ตัวออกจากชั้น ถ้ามีม้วนของฟิล์มพวกนี้อยู่ในกล้อง ให้กรอก่อนอัปเดต

**ก๊อปโฟลเดอร์ `ML` ทั้งโฟลเดอร์จาก zip ลงการ์ด** ไม่ใช่แค่ `autoexec.bin`: ตารางสีของฟิล์มเป็นไฟล์ใน `ML/DARKROOM` แล้ว
ถ้าไม่มี ห้องมืดจะหยุดและขึ้นว่า "no colour table"

<table>
<tr>
<td width="50%"><img src="ml-dev/filmos/preview/develop-size.png" alt="เลือกขนาดรูปก่อนล้าง"></td>
<td width="50%"><img src="ml-dev/filmos/preview/prints-zoom.png" alt="ซูมเข้าไปในรูปที่ล้างแล้ว"></td>
</tr>
<tr>
<td><b>รูปใหญ่ขึ้น</b> เลือก Small, Medium หรือ Large ก่อนเริ่มล้าง ใหญ่สุด 2592 × 1728 จากกล้อง 18 MP</td>
<td><b>ซูมได้</b> ตอนดูรูป หมุนวงล้อเพื่อซูมเข้า และกดลูกศรเพื่อเลื่อนดู</td>
</tr>
<tr>
<td><img src="ml-dev/filmos/preview/hud-rangefinder.png" alt="ช่องมองแบบ rangefinder"></td>
<td><img src="ml-dev/filmos/preview/home.png" alt="Home"></td>
</tr>
<tr>
<td><b>ช่องมอง 4 แบบ</b> Classic (แบบ SLR เดิม), Minimal, Rangefinder และ Clean ที่ <i>Settings → Viewfinder</i></td>
<td><b>Home สั้นลง</b> สิ่งที่ต้องทำต่อไปอยู่บนสุด ตามด้วย Darkroom และ Settings มีแบตเตอรี่ทุกหน้า</td>
</tr>
</table>

ใน 0.2 ยังมี date stamp, white balance ของกล้องเอง, ชั้นของฟิล์มที่ใส่ล่าสุด, Settings หน้าเดียว และ film OS
เป็นโมดูลบนทุกรุ่น **ทั้งหมดทีละเวอร์ชัน: [CHANGELOG.th.md](CHANGELOG.th.md)**

### รูปที่ล้างได้ใหญ่แค่ไหน

ห้องมืดในกล้องล้างได้ 3 ขนาด เลือกตอนเริ่มล้าง (กด *INFO* ที่หน้า Darkroom กล้องจะถามและจำค่าไว้)
หรือที่ *Settings → Print size*

| | ภาพแนวนอน จากกล้อง 18 MP | คืออะไร | ซูมในกล้อง |
|---|---|---|---|
| **Small** | 720 × 480 (0.35 MP) | เท่าจอกล้อง เร็วที่สุด | ไม่ได้ |
| **Medium** | 1728 × 1152 (2 MP) | หนึ่งในสามของเซนเซอร์ต่อด้าน | × 2.4 |
| **Large** | 2592 × 1728 (4.5 MP) | ครึ่งหนึ่งของเซนเซอร์ต่อด้าน | × 1.8 และ × 3.6 |
| **Darkrooms บนคอม** | เต็มขนาด RAW 5184 × 3456 (18 MP) | ทุกพิกเซล | |

- ภาพแนวตั้งได้ขนาดเดียวกัน หมุนเป็นแนวตั้ง เซนเซอร์รุ่นอื่นได้ตามสัดส่วน: Large เป็น 2736 × 1824 บน 6D และ 2880 × 1920 บน 5D Mark III
- รูปใหญ่ใช้เวลานานขึ้น: คิดจากปริมาณงาน Medium ราว 2.6 เท่าของ Small และ Large ราว 4.4 เท่า
  (บน EOS M กับ 0.2.3 วัดได้ 22 ถึง 27 วินาทีต่อรูปที่ Small และราว 50 วินาทีที่ Medium)
  หน้า Darkroom บอกเวลาก่อนเริ่ม โดยคิดจากรูปที่กล้องเคยล้างที่ขนาดนั้น
- JPEG ใน `DCIM` มีขนาดตามที่เลือก รูป Medium และ Large มีไฟล์สำหรับซูมเก็บบนการ์ดด้วย (รูปละ 2 MB และ 4.5 MB)
- ถ้ากล้องมีหน่วยความจำไม่พอสำหรับขนาดที่เลือก กล้องจะล้างขนาดถัดลงมาให้ และบอกบนจอ
- อยากได้รูปของม้วนเดิมใหญ่ขึ้นทีหลัง: *Delete → Prints only* ที่หน้า Darkroom แล้วล้างใหม่
  ไฟล์ RAW ยังอยู่บนการ์ดครบ จะเอาไปล้างเต็มขนาดบนคอมด้วย **[Darkrooms](#ล้างบนคอม-darkrooms)** ก็ได้

ทุกหน้าจอและทุกปุ่ม: **[คู่มือในกล้อง](docs/MANUAL.th.md)**

### Basic หรือ Realistic

<table>
<tr>
<td width="50%"><img src="ml-dev/filmos/preview/film-mode.png" alt="Film mode ในหน้าตั้งค่า"></td>
<td width="50%"><img src="ml-dev/filmos/preview/end-of-roll.png" alt="ม้วนที่ถ่ายครบในโหมด Basic"></td>
</tr>
<tr>
<td><b>เลือกความสมจริง</b> <i>Settings → Film mode</i></td>
<td><b>Basic</b> (ค่าเริ่มต้น) ถ่ายรูปสุดท้ายแล้วม้วนจบเอง ส่งเข้าห้องมืดได้เลย ไม่ต้องกรอฟิล์ม</td>
</tr>
</table>

- **Basic:** ถ่ายเสร็จก็ล้างได้เลย ถ้าจะจบกลางม้วน กด *Finish roll* ที่หน้าของม้วน (แถวแรกของ Home)
- **Realistic:** เหมือนกล้องฟิล์มจริง ต้องกรอฟิล์มกลับก่อนถึงจะล้างได้
- ทั้งสองโหมดเก็บม้วนบนการ์ดเหมือนกัน Darkrooms จึงอ่านได้ทั้งคู่

### กล้อง DSLR: หน้าจอฝาบนกล้องฟิล์ม

<p align="center"><img src="ml-dev/filmos/preview/plate.png" alt="หน้าจอฝาบนบนจอหลังของ DSLR" width="720"></p>

DSLR ถ่ายผ่านช่องมองกระจก ไม่มี LiveView ให้วาด HUD ทับ ถ้าใส่ฟิล์มไว้และไม่ได้เปิด LiveView
จอหลังจะกลายเป็นฝาบนของกล้องฟิล์ม:

- ความเร็วชัตเตอร์ รูรับแสง และเลขรูป เป็นตัวเลขใหญ่แบบ 7 ส่วน
- ฟิล์มที่ใส่และ ISO
- เข็มวัดแสง −2 ถึง +2 สต็อป และแถบบอกรูปที่เหลือ
- ขึ้น WIND ON เมื่อต้องขึ้นฟิล์มรูปถัดไป

เอาตาแนบช่องมองแล้วจอจะดับเอง ถ้าเปิด LiveView ก็จะกลับเป็น HUD แบบช่องมองเหมือนเดิม
*ใหม่ใน 0.1.1 ยังรอคนทดสอบบน DSLR: ดู [กล้องที่รองรับ](#กล้องที่รองรับ)*

---

## ฟิล์ม 89 แบบ

มีทั้งฟิล์มสีเนกาทีฟ สไลด์ ขาวดำ และฟิล์มภาพยนตร์ แยกไว้บนชั้นวาง 4 ชั้น ฟิล์มแต่ละแบบมีสี เกรน
และ halation เป็นของตัวเอง ม้วนหนึ่งเลือกได้ 36, 24 หรือ 12 รูป Darkrooms ทำให้ภาพนุ่มลงตามฟิล์มแต่ละแบบด้วย
แต่ห้องมืดในกล้องไม่มีขั้นตอนนี้ ([เหตุผล](ml-dev/DEVELOPING.md#the-fine-detail-and-a-stage-that-was-not-added))

<!-- samples: docs/samples/<film>.jpg (3:2), made by ml-dev/films/pictures.py from ml-dev/films/sample/SAMPLE.CR2 -->
<table>
<tr>
<td width="33%"><img src="docs/samples/portra400.jpg" alt="Kodak Portra 400"><br><b>Kodak Portra 400</b><br><sub>สีผิวอุ่นนุ่ม ไฮไลต์ละมุน</sub></td>
<td width="33%"><img src="docs/samples/gold200.jpg" alt="Kodak Gold 200"><br><b>Kodak Gold 200</b><br><sub>แสงทองยามเย็นได้ทั้งวัน</sub></td>
<td width="33%"><img src="docs/samples/ektar100.jpg" alt="Kodak Ektar 100"><br><b>Kodak Ektar 100</b><br><sub>สีจัด เกรนละเอียดมาก</sub></td>
</tr>
<tr>
<td><img src="docs/samples/superia400.jpg" alt="Fujicolor Superia 400"><br><b>Fujicolor Superia 400</b><br><sub>เงาออกเขียว ฟิล์มถ่ายเล่นทุกวัน</sub></td>
<td><img src="docs/samples/velvia50.jpg" alt="Fujichrome Velvia 50"><br><b>Fujichrome Velvia 50</b><br><sub>ฟิล์มสไลด์สีสด คอนทราสต์แรง</sub></td>
<td><img src="docs/samples/kodachrome64.jpg" alt="Kodak Kodachrome 64"><br><b>Kodak Kodachrome 64</b><br><sub>สีแบบนิตยสารยุค 70</sub></td>
</tr>
<tr>
<td><img src="docs/samples/cinestill800t.jpg" alt="CineStill 800T"><br><b>CineStill 800T</b><br><sub>ฟิล์มหนังแสงไฟ กลางคืนออกฟ้า</sub></td>
<td><img src="docs/samples/pro400h.jpg" alt="Fujifilm Pro 400H"><br><b>Fujifilm Pro 400H</b><br><sub>สีพาสเทลโปร่ง มีชั้นสีที่สี่</sub></td>
<td><img src="docs/samples/trix400.jpg" alt="Kodak Tri-X 400"><br><b>Kodak Tri-X 400</b><br><sub>ขาวดำคอนทราสต์ดิบ คลาสสิกของสตรีท</sub></td>
</tr>
</table>

**[ดูฟิล์มทั้ง 89 แบบ บนรูปเดียวกัน →](FILMS.md)**

<!-- film-states:start -->
**ยังไม่มี film stock ใดใน 89 แบบที่วัดเทียบกับฟิล์มจริงแล้ว** 76 แบบเป็นลุค "ในสไตล์ของ" ฟิล์มนั้น และยังไม่ได้วัด 2 แบบ (Kodak HIE Infrared, Rollei Infrared 400) เป็นภาพจำลองความรู้สึกของฟิล์มอินฟราเรด เพราะ Canon ที่ยังมีฟิลเตอร์อินฟราเรดอยู่บันทึกสิ่งที่ฟิล์มแบบนั้นบันทึกไม่ได้ 8 แบบ (XWeekly Kodachrome 64, XWeekly Pacific Blues, XWeekly Vintage Kodachrome, XWeekly Reggie's Portra, XWeekly Superia 800, Fujifilm Classic Chrome, Fujifilm Classic Negative, Fujifilm Eterna) ทำตาม film simulation ของกล้อง Fujifilm หรือสูตรของ Fuji X Weekly ซึ่งเป็นลุคของกล้องดิจิทัล จึงไม่มีม้วนฟิล์มให้วัดเทียบ และ 3 แบบ (CineStill 400T, M-Film Nocturne 3200, M-Film Nighthawk 3200) เป็นลุคของ M-Film เอง ไม่ได้แทนฟิล์มจริงตัวใด film stock จะนับว่าวัดแล้วเมื่อสีและโทนอยู่ใน pass mark ของสแกนจากแล็บของฟิล์มจริงม้วนหนึ่ง ที่ถ่ายคู่กับ Canon: [วิธีที่ film stock จะนับว่าวัดแล้ว](docs/paired-shot.th.md) · [สถานะของ film stock ทุกตัว](FILMS.md)
<!-- film-states:end -->

สีของฟิล์ม 53 แบบมาจากตารางจำลองฟิล์มของ [Pat David](https://patdavid.net) ซึ่งเผยแพร่ภายใต้
[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/) โดยเอามาจาก G'MIC ผ่านชุด [Film-Luts](https://github.com/YahiaAngelo/Film-Luts)
ตารางพวกนี้เป็นลุคที่ทำด้วยตา ไม่ใช่ค่าที่วัดจากฟิล์มจริง ([THIRD_PARTY.md](THIRD_PARTY.md#the-film-colour-tables-cc-by-sa-40))
อีก 20 แบบ (Portra 160, 400, 800, Portra 800 push 1 และ push 2, Ektar 100, Gold 200, UltraMax 400, Kodachrome 64, Ektachrome E100, Pro 400H, C200, X-TRA 400, Velvia 100, Provia 100F, Vision3 50D, 200T, 250D, 500T, Verita 200D) มาจาก
[spektrafilm](https://github.com/andreavolpato/spektrafilm) ของ Andrea Volpato (CC BY-SA 4.0) ซึ่งสร้างฟิล์มแต่ละตัวจากข้อมูลของผู้ผลิต
([เทียบกันอย่างไร](docs/spektrafilm.md)) ที่เหลือมาจากโมเดลฟิล์มของ M-Film เอง ([`ml-dev/films/films.py`](ml-dev/films/films.py))

---

## กล้องที่รองรับ

M-Film ทำบน EOS M และใช้ได้จริงบนรุ่นนั้น ตอนนี้ build ได้แล้วกับทุกรุ่นที่ Magic Lantern เองใช้ได้อย่างเสถียร
(DIGIC 4 และ 5) ตอนนี้มีคนลองบนกล้องจริงไปเกือบทุกรุ่นแล้ว ตารางด้านล่างบอกว่าแต่ละรุ่นไปถึงไหนและยังติดอะไร ถ้าคุณมีรุ่นที่ยัง *รอคนทดสอบ* ช่วยทดสอบได้:
[TESTING.md](TESTING.md) บอกวิธีไว้ (ใช้เวลาประมาณ 20 นาที และถอดกลับได้เสมอ)

<!-- cameras:start -->
| กล้อง | เฟิร์มแวร์ Canon | สถานะ | หมายเหตุ | ไฟล์ลงการ์ด |
|---|---|---|---|---|
| Canon EOS M | 2.0.2 | ✅ **ใช้ได้** | ตั้งแต่ 0.2 film OS โหลดเป็นโมดูลบนรุ่นนี้ด้วย (เหมือน 550D และ 650D) และใช้งานได้: ลองแล้วกับ 0.2.3 ถ่ายและล้างม้วนในกล้องได้ 0.2 ซ่อนสเกลชดเชยแสงของ Canon ที่ทับช่องมองได้ที่ *Advanced → Hide Canon's graphics* ([#67](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/67)) | `mfilm-eosm-202-<version>.zip` |
| Canon EOS 5D Mark II | 2.1.2 | ✅ **ใช้ได้** | ใช้ได้ตั้งแต่ 0.1.3 ซึ่ง build ที่เล็กลงไม่ค้างตอนเปิดเครื่องแล้ว และแก้รูปสีชมพู ([#18](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/18), [#32](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/32)) เจ้าของอีกคนก็แจ้งว่าไม่ค้าง ([#157](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/157)) ตั้งแต่ 0.2 film OS โหลดเป็นโมดูลบนรุ่นนี้ด้วย และใช้งานได้: ลองแล้วกับ 0.2.4 บน firmware 2.1.2 เปิดเครื่องไม่ค้าง ชั้นฟิล์มใช้ได้ ใส่ฟิล์มได้ ถ่ายและตัวนับเฟรมทำงาน และภาพฝาบนกล้องขึ้นตอนไม่ได้เปิด LiveView ([#238](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/238)) ห้องมืดในกล้องยังไม่มีคนลองบน 0.2 ลองล้างม้วนแล้วแจ้งผลได้ | `mfilm-5d2-212-<version>.zip` |
| Canon EOS 5D Mark III (firmware 1.1.3) | 1.1.3 | ✅ **ใช้ได้** | ใช้ได้ตั้งแต่ 0.1.3 เปิดและถ่ายได้ ห้องมืดในกล้องหาไฟล์ RAW เจอและล้างได้ทั้งม้วน ([#31](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/31)) 0.2 ยังไม่มีคนยืนยันบนรุ่นนี้ ลองแล้วแจ้งผลได้ | `mfilm-5d3-113-<version>.zip` |
| Canon EOS 5D Mark III (firmware 1.2.3) | 1.2.3 | ✅ **ใช้ได้** | ใช้ได้ตั้งแต่ 0.1.3 เปิดและถ่ายได้ ([#16](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/16), [#37](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/37)) ก่อน 0.1.3 ห้องมืดหาไฟล์ RAW ไม่เจอ การแก้เหมือนกันทั้งสอง firmware และ 5D Mark III ล้างได้ทั้งม้วนแล้ว ([#31](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/31)) 0.2 ยังไม่มีคนยืนยันบนรุ่นนี้ ลองแล้วแจ้งผลได้ | `mfilm-5d3-123-<version>.zip` |
| Canon EOS 6D | 1.1.6 | ✅ **ใช้ได้** | ใช้ได้ตั้งแต่ 0.1.2 ([#17](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/17), [#22](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/22)) ตั้งแต่ 0.2 film OS โหลดเป็นโมดูลบนรุ่นนี้ด้วย (เหมือน 550D และ 650D) และใช้งานได้: ลองแล้วกับ 0.2.1 ทั้งชั้นฟิล์มกับปุ่มหมุนสองตัว และรูปขนาดใหญ่ขึ้นจากห้องมืดในกล้อง ([#17](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/17)) ระหว่างบันทึกรูปลงการ์ด จอของ Canon ยังขึ้นมา แล้วจอของ M-Film จึงกลับมา ([#17](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/17)) 0.2 ทำให้ตัวเลขสว่างเมื่อหมุนปุ่ม ([#23](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/23)) ถ้ายังมืดอยู่แจ้งได้ | `mfilm-6d-116-<version>.zip` |
| Canon EOS 6D Mark II | 1.1.1 | ⚠️ ลองแล้ว ยังมีปัญหา | ลองแล้ว: ใช้งานได้ถึงขั้นล้างม้วนในกล้อง แต่ firmware ของ Canon เองหยุดทำงานสามครั้งระหว่างล้างม้วน (`ASSERT 0`, TimeCodeMaster.c:467, ธ.ค. 2026) ตอนนี้ห้องมืดพักนานขึ้นระหว่างทำงานและบันทึกไว้ว่ากำลังทำอะไรอยู่ แต่ยังไม่ยืนยันว่าอาการหายแล้ว ให้ล้างตอนแบตเตอรี่เต็ม และส่ง `ML/FILMROLL.LOG` มาถ้ากล้องหยุด เป็นกล้อง DIGIC 7 ตัวแรก ใช้การรองรับของ Magic Lantern เอง (รุ่น Midsummer 2025) ซึ่งยังใหม่อยู่ ต้องใช้ firmware 1.1.1 ของ Canon เท่านั้น ใส่ฟิล์มแล้วกล้องจะไม่ปรับ ISO, white balance และ picture style ให้ (เหมือนบน 1300D) เพราะ Magic Lantern ยังเปลี่ยนค่ากล้องบนรุ่นนี้ไม่ได้ ให้ตั้ง white balance เป็น Daylight เอง (Tungsten สำหรับฟิล์มทังสเตน) ลุคฟิล์มจะมาตอนล้างฟิล์ม | `mfilm-6d2-111-<version>_BETA.zip` |
| Canon EOS 50D | 1.0.9 | ✅ **ใช้ได้** | ใช้ได้ ([#43](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/43)) 0.1.5 วาดจอใหม่เมื่อ Canon วาดทับ แต่อาจยังกะพริบอยู่เล็กน้อยเหมือนบน 500D 0.1.6 ประกอบภาพฝาบนกล้องนอกจอก่อน แล้ววาดกลับเฉพาะแถวที่ Canon วาดทับ รอรายงานใน [#64](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/64) ตั้งแต่ 0.2 film OS โหลดเป็นโมดูลบนรุ่นนี้ด้วย และใช้งานได้: ลองแล้วกับ 0.2.4 บน firmware 1.0.9 ใส่ฟิล์มได้ และภาพฝาบนกล้องขึ้นตอนไม่ได้เปิด LiveView ([#211](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/211)) ใน 0.2.4 HUD ในช่องมองไม่ขึ้นใน LiveView เมื่อเปิด *Movie display* ในเมนูของ Canon แก้แล้วใน 0.2.5 ([#221](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/221)) แต่ยังไม่ได้ลองบนกล้อง | `mfilm-50d-109-<version>.zip` |
| Canon EOS 60D | 1.1.1 | ✅ **ใช้ได้** | ใช้ได้ตั้งแต่ 0.1.3 ([#25](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/25)) 0.1.5 ตั้งการหมุนจอเองได้ ([#49](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/49)) ตั้งแต่ 0.2 film OS โหลดเป็นโมดูลบนรุ่นนี้ด้วย และใช้งานได้: ลองแล้วกับ 0.2.4 บน firmware 1.1.1 ชั้นฟิล์มใช้ได้กับปุ่มหมุนทั้งสองตัว ใส่ฟิล์มและนับเฟรมได้ และเปิดหน้าห้องมืดได้ ([#220](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/220)) ถ้าการ์ดมีโฟลเดอร์ DCIM ของอุปกรณ์อื่นอยู่ก่อน (`100DMCR6`) Canon จะถ่ายลงโฟลเดอร์นั้น และห้องมืดของ 0.2.4 หา RAW พวกนั้นไม่เจอ (ขึ้น "0 prints") 0.2.5 หาเจอในโฟลเดอร์อื่นที่เลขเดียวกัน ([#222](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/222)) แต่ยังไม่ได้ลองบนกล้อง | `mfilm-60d-111-<version>.zip` |
| Canon EOS 70D | 1.1.2 | ✅ **ใช้ได้** | ใช้ได้ตั้งแต่ 0.1.5 แบบ film OS เป็นโมดูล ([#40](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/40)) กับ 0.2.4 บน firmware 1.1.2 โหลดและล้างฟิล์มในกล้องได้ และเจ้าของอีกคนแจ้งว่า M-Film รุ่นใหม่กว่าใช้ได้ไม่มีปัญหา ([#58](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/58)) บน 70D เครื่องหนึ่ง 0.1.5 ติดตั้ง Magic Lantern ได้ แต่เปิดเครื่องแล้วเข้า firmware ของ Canon ([#58](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/58)) | `mfilm-70d-112-<version>.zip` |
| Canon EOS 100D / Rebel SL1 / Kiss X7 | 1.0.1 | ✅ **ใช้ได้** | ใช้ได้ แบบ film OS เป็นโมดูลตั้งแต่ 0.1.5 ([#48](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/48)) 0.1.6 ชุดแรก (8 พ.ย.) ชั้นฟิล์มกะพริบและกดปุ่มไม่ได้ แก้แล้วใน zip ที่ build ใหม่เมื่อ 9 พ.ย. และใน 0.2 ผู้ทดสอบยืนยันว่ากลับมาใช้ได้ ([#73](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/73)) | `mfilm-100d-101-<version>.zip` |
| Canon EOS 500D / Rebel T1i / Kiss X3 | 1.1.1 | ✅ **ใช้ได้** | ใช้ได้ ([#44](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/44)) 0.1.5 วาดจอใหม่เมื่อ Canon วาดทับ แต่ยังกะพริบอยู่เล็กน้อย 0.1.6 ประกอบภาพฝาบนกล้องนอกจอก่อน แล้ววาดกลับเฉพาะแถวที่ Canon วาดทับ ยังกะพริบอยู่ไหม แจ้งได้ที่ [#64](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/64) ตั้งแต่ 0.2 film OS โหลดเป็นโมดูลบนรุ่นนี้ด้วย และใช้งานได้: ลองแล้วกับ 0.2.4 บน firmware 1.1.1 ถ่ายและล้างม้วนในกล้องได้ ขนาด Medium (1584 × 1056) ใช้เวลาราว 30 วินาทีต่อเฟรม ([#207](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/207)) ระหว่างบันทึกรูปลงการ์ด จอของ Canon ยังขึ้นมาแวบหนึ่ง ([#64](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/64)) | `mfilm-500d-111-<version>.zip` |
| Canon EOS 550D / Rebel T2i / Kiss X4 | 1.0.9 | ✅ **ใช้ได้** | ใช้ได้ตั้งแต่ 0.1.5 แบบโมดูล ห้องมืดในกล้องครบ ([#48](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/48), [#50](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/50)) | `mfilm-550d-109-<version>.zip` |
| Canon EOS 600D / Rebel T3i / Kiss X5 | 1.0.2 | ✅ **ใช้ได้** | เปิดและถ่ายได้ตั้งแต่ 0.1.5 แบบโมดูล ([#46](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/46)) บน 600D ของผู้ทดสอบ ห้องมืดในกล้องล้างได้ครบทั้งสามขนาด ขนาด Large ใช้เวลาราวนาทีละเฟรม และ HUD ทุกแบบแสดงใน LiveView ได้ ([#153](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/153)) ให้ตั้ง Image quality เป็น RAW | `mfilm-600d-102-<version>.zip` |
| Canon EOS 650D / Rebel T4i / Kiss X6i | 1.0.4 | ✅ **ใช้ได้** | ใช้ได้ แบบ film OS เป็นโมดูล ห้องมืดในกล้องครบ ([#54](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/54)) ตั้งแต่ 0.1.3 ถึง 0.1.5 zip ปกติไม่มีห้องมืด (ถ้าห้องมืดอยู่ในตัว 650D เปิดไม่ขึ้น [#34](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/34)) ถ้าใช้ 0.1.5 ให้เอา `-module.zip` | `mfilm-650d-104-<version>.zip` |
| Canon EOS 700D / Rebel T5i / Kiss X7i | 1.1.5 | ⚠️ ลองแล้ว ยังมีปัญหา | build แบบโมดูลของ 0.1.5 ใช้ได้บน 700D ของผู้ทดสอบ ห้องมืดในกล้องครบ ([#19](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/19)) แต่เมนูของ M-Film กับของ Canon ยังวาดทับกันเป็นบางครั้ง 0.1.6 ยึดจอของ Canon ไว้ตอนเปิด film OS และตอนปิดกลับไปที่ HUD รอรายงาน ตั้งแต่ 0.1.3 ถึง 0.1.5 zip ปกติไม่มีห้องมืด ถ้าใช้ 0.1.5 ให้เอา `-module.zip` | `mfilm-700d-115-<version>_BETA.zip` |
| Canon EOS 1100D / Rebel T3 / Kiss X50 | 1.0.5 | ✅ **ใช้ได้** | ใช้ได้บน 1100D ของผู้ทดสอบ ([#81](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/81), [#109](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/109)) ทั้งการถ่าย ตัวนับเฟรมใน LiveView (ช่องมองแบบออปติคัลของรุ่นนี้ไม่มีที่แสดงตัวนับ) และห้องมืดในกล้องครบทั้งสามขนาด ใช้เวลาราว 11, 24 และ 37 วินาทีต่อเฟรมสำหรับ Small, Medium และ Large firmware ล่าสุดของ Canon สำหรับรุ่นนี้คือ 1.0.6 แต่ M-Film ต้องใช้ 1.0.5 ถ้ากล้องเป็น 1.0.6 ให้ลงตัวอัปเดต 1.0.5 ของ Canon กลับก่อน ([#81](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/81)) ไม่อย่างนั้น *Firmware ver.* → update อาจค้างที่ *Loading* ([TESTING.md](TESTING.md#if-firmware-ver--update-stays-on-loading)) | `mfilm-1100d-105-<version>.zip` |
| Canon EOS 1200D / Rebel T5 / Kiss X70 | 1.0.2 | 🧪 build ได้แล้ว รอคนทดสอบ | ใหม่ใน 0.2.5 ใช้พอร์ต 1200D (1.0.2) ของ Magic Lantern ที่ปรับให้เข้ากับ base (ยังไม่อยู่ใน Magic Lantern) เปิดเข้า film OS ได้แล้วบน 1200D ของผู้ทดสอบ ([#187](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/187)) ลองถ่ายและล้างฟิล์มแล้วแจ้งผลได้ | `mfilm-1200d-102-<version>_BETA.zip` |
| Canon EOS 1300D / Rebel T6 / Kiss X80 | 1.1.0 | 🧪 build ได้แล้ว รอคนทดสอบ | ใหม่ใน 0.2.1 ใช้พอร์ต 1300D ของ Magic Lantern ที่ยังใหม่และเป็นรุ่นทดลอง ติดตั้งด้วย mlinstall ผ่าน USB ไม่ใช่การอัปเดต firmware ([TESTING.md](TESTING.md#canon-eos-1300d)) ใส่ฟิล์มแล้วกล้องจะไม่ปรับ ISO, white balance และ picture style ให้ เพราะ Magic Lantern ยังเปลี่ยนค่ากล้องบน 1300D ไม่ได้ ลุคฟิล์มจะมาตอนล้างฟิล์ม ให้ตั้ง white balance ของกล้องเป็น Daylight เอง (Tungsten สำหรับฟิล์มทังสเตน) เพราะห้องมืดล้างด้วย white balance ที่กล้องตั้งอยู่ firmware 1.1.0 ของ Canon มีสองแบบ ถ้าเปิดเครื่องแล้วค้าง ให้ถอดแบตแล้วใส่การ์ดเดิมกลับ 1300D ของคนลองคนแรกค้างตอนเปิดเครื่องกับ 0.2.1 และ 0.2.3 เพราะพอร์ต 1300D ของ Magic Lantern เรียกใช้ lock ที่ยังไม่ได้สร้าง ([#85](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/85)) การแก้ของเขาอยู่ใน 0.2.4 เมื่อแก้แล้ว ชั้นฟิล์ม การถ่ายทั้ง viewfinder และ LiveView และห้องมืดในกล้องใช้ได้หมดบนกล้องของเขา ให้ใช้ 0.2.4 ขึ้นไป แล้วแจ้งผลได้ | `mfilm-1300d-110-<version>_BETA.zip` |
| Canon EOS M2 | 1.0.3 | 🧪 build ได้แล้ว รอคนทดสอบ | ใหม่ ใช้พอร์ต Magic Lantern สำหรับ M2 ที่คนในชุมชน Magic Lantern ทำ ไม่ได้อยู่ใน source ของ Magic Lantern เอง และยังไม่มีใครลองกับ M-Film firmware ล่าสุดของ Canon สำหรับรุ่นนี้คือ 1.0.4 แต่ M-Film ต้องใช้ 1.0.3 ให้คงไว้ที่ 1.0.3 อย่าอัปเดตเป็น 1.0.4 ใน zip ไม่มี `ML-SETUP.FIR` จึงใช้ *Firmware ver.* → update ตั้งให้กล้องเปิด Magic Lantern ไม่ได้ ตอนนี้ใช้ได้กับ M2 ที่เปิด Magic Lantern จากการ์ดได้อยู่แล้ว ([TESTING.md](TESTING.md#canon-eos-m2)) mlinstall อาจตั้งให้ได้เหมือนบน 1300D แต่ยังไม่มีใครลองบน M2 ลองแล้วแจ้งผลได้ | `mfilm-eosm2-103-<version>_BETA.zip` |

**ยังไม่รองรับ:** 5D Mark IV, 5DS R, 7D Mark II, 77D, 80D, 200D, 750D, 850D, M50, R, R5, R6, RP, SX70 HS, SX740 HS (Magic Lantern เองยังเป็นรุ่นทดลองบนกล้องเหล่านี้) · 7D (source ปัจจุบันของ Magic Lantern build รุ่นนี้ไม่ได้) · 800D, M6 (Magic Lantern ยังไม่มีพอร์ตสำหรับรุ่นนี้)
<!-- cameras:end -->

✅ ลองบนกล้องแล้ว ใช้ได้ · ⚠️ ลองแล้ว ยังมีปัญหา · 🧪 build ได้แล้ว รอคนลอง ตั้งแต่ 0.2 film OS เป็นโมดูลบนทุกรุ่น ([เหตุผล](ml-dev/MEMORY.md)) รุ่นละ zip เดียว *0.2 ยังไม่มีคนยืนยันบนรุ่นนี้* คือกล้องใช้ได้ถึง 0.1.6 ตอนที่ film OS ยัง build รวมอยู่ในตัว แต่ยังไม่มีใครบอกว่าโมดูลของ 0.2 เปิดขึ้นบนรุ่นนั้นไหม ไฟล์ลงการ์ดอยู่ใน [release ของ M-Film](https://github.com/HNGSeries/mfilm-canon-film-simulation/releases/latest) แต่ละเวอร์ชัน ส่วนของ 6D Mark II อยู่ใน [`dist/`](dist/) ของ repo นี้ ตั้งแต่ 0.2.5 ชื่อ zip บอกรุ่นกล้อง เฟิร์มแวร์ และเวอร์ชัน เช่น `mfilm-eosm-202-0.2.5.zip` ส่วนกล้องที่ยังไม่มีคนลอง หรือลองแล้วยังมีปัญหา มี `_BETA` ต่อท้าย (`mfilm-eosm2-103-0.2.5_BETA.zip`) ของ 0.2.4 เป็น `M-Film-0.2.4-camera-EOSM.202.zip` และถึง 0.2.3 ชื่อ zip ยังไม่มีเวอร์ชัน เช่น `M-Film-camera-EOSM.202.zip`
รายชื่อกล้องอยู่ที่ [`ml-dev/cameras.txt`](ml-dev/cameras.txt) วิธีทำให้กล้องรุ่นอื่นอยู่ใน [PORTING.md](PORTING.md)

### ลงในกล้อง

1. เฟิร์มแวร์ Canon ต้องตรงกับในตารางเป๊ะๆ (MENU → แท็บตั้งค่าแท็บสุดท้าย → *Firmware ver.*)
2. แตกไฟล์ลงการ์ดของรุ่นคุณลงการ์ด SD ใส่การ์ดในกล้อง แล้วกด *Firmware ver.* → update ครั้งเดียว
   หลังจากนั้นเปิดกล้องด้วยการ์ดใบนั้น M-Film จะเปิดขึ้นมาพร้อมกล้องเลย
3. ในเมนู Canon ตั้ง **Image quality** (คุณภาพของภาพ) เป็น **RAW** (RAW+JPEG ก็ได้) และ **Image review** เป็น **Off**
   ห้องมืดล้างจากไฟล์ RAW รูปที่ถ่ายเป็น JPEG ล้างไม่ได้
4. ขั้นตอนเต็มและวิธีถอดออก: [TESTING.md](TESTING.md) จะ build เอง: `ml-dev/build_fork.sh <กล้อง>`

### อัปเดตเป็นเวอร์ชันใหม่

อย่าแตกไฟล์เวอร์ชันใหม่ทับของเดิม ไฟล์เก่าที่ค้างอยู่ทำให้กล้องรวนได้ ให้เริ่มจากการ์ดเปล่าแทน:

1. **จบม้วนที่ใส่อยู่** แล้วล้างให้เสร็จ (ในกล้องหรือด้วย Darkrooms) ลงใหม่แล้วจะไม่มีม้วนค้างอยู่
2. **ก๊อปรูปออกจากการ์ด** (โฟลเดอร์ `DCIM`) รวมโฟลเดอร์ JPEG ที่ล้างแล้วด้วย
3. **ฟอร์แมตการ์ดในกล้อง** แล้วเลือกลบ Magic Lantern ออก
4. **แตกไฟล์เวอร์ชันใหม่**ลงการ์ด เหมือนตอนลงครั้งแรก
5. ใส่การ์ดในกล้อง กด *Firmware ver.* → update อีกครั้ง แล้วเปิดกล้อง

ค่าที่ตั้งไว้ (ฟิล์ม สีจอ Film mode) จะกลับเป็นค่าเริ่มต้น ต้องตั้งใหม่

---

## ล้างบนคอม: Darkrooms

กล้องล้างม้วนได้เองแต่ช้า **Darkrooms** ล้างบนคอมได้เร็วกว่ามาก เสียบกล้อง (หรือใส่การ์ดในเครื่องอ่านการ์ด)
แล้วเปิด Darkrooms โปรแกรมจะเจอกล้องเอง แสดงทุกม้วนที่ถ่ายพร้อมฟิล์มของม้วนนั้น แล้วล้างแบบความละเอียดเต็ม

<table>
<tr>
<td width="50%"><img src="docs/images/app-rolls.jpg" alt="ม้วนฟิล์ม"></td>
<td width="50%"><img src="docs/images/app-darkroom.jpg" alt="กำลังล้างม้วน"></td>
</tr>
<tr>
<td><b>ม้วนของคุณ</b> แต่ละม้วนมีกลักฟิล์มและแถบรูปของม้วนนั้น ล้างทั้งม้วนหรือเลือกเฉพาะบางรูปก็ได้</td>
<td><b>ไฟแดงขึ้น</b> รูปออกมาจากถาดน้ำยาแล้วไปแขวนตากบนราว</td>
</tr>
<tr>
<td><img src="docs/images/app-lights-on.jpg" alt="เปิดไฟ: ม้วนและ contact sheet"></td>
<td><img src="docs/images/app-develop.jpg" alt="ตั้งค่าการล้าง"></td>
</tr>
<tr>
<td><b>เปิดไฟ</b> ทุกม้วนได้ contact sheet และโฟลเดอร์ของตัวเอง</td>
<td><b>ละเอียดเต็มที่</b> ใช้ทุกพิกเซลของ RAW, JPEG สี 4:4:4, เก็บ EXIF ไว้ และใส่วันที่บนรูปได้</td>
</tr>
</table>

### ฟรี หรือ Full

| | ฟรี | Darkrooms Full |
|---|---|---|
| ล้างได้ต่อวัน | 2 ม้วน ม้วนละไม่เกิน 36 รูป นับตอนล้าง (ล้างม้วนเดิมซ้ำในวันเดียวกันไม่นับเพิ่ม ม้วนที่ล้างแล้วไม่ได้รูปเลยก็ไม่นับ) | ไม่จำกัด |
| ทุกฟิล์ม เต็มความละเอียด EXIF และ contact sheet | ✓ | ✓ |
| *Fast*: ใช้ทุก core พร้อมกัน | | ✓ |
| ราคา | ฟรี (ใช้บัญชี Google) | **US$2.99 ต่อเดือน** หรือ **US$14.99 จ่ายครั้งเดียว** (หน้าจ่ายเงินแสดงเป็นสกุลเงินของคุณ) อัปเดตฟรี |

ห้องมืดในกล้องยังฟรีและไม่จำกัดเหมือนเดิม Darkrooms ผูกกับ**บัญชี Google** ไม่มี key ให้กรอกหรือต้องเก็บ
กดป้ายมุมขวาบน → *Sign in with Google* แล้วเลือก *Get it monthly* หรือ *Get it for life* จ่ายเงินแล้วโปรแกรมเปลี่ยนเป็น Full เองในไม่กี่วินาที
1 บัญชีใช้ได้ **2 เครื่อง**พร้อมกัน ทั้งฟรีและ Full (เครื่องที่ 2 ก็ login ด้วยบัญชี Google เดียวกัน) ยกเลิกรายเดือนได้ทุกเมื่อในโปรแกรม
(*Manage the subscription*) ใช้ได้ต่อจนครบเดือนที่จ่ายแล้ว
[นโยบายความเป็นส่วนตัว](https://darkrooms-licence.suphalapruksasathit.workers.dev/privacy): รูปของคุณไม่ออกจากคอมเลย

### ดาวน์โหลด

โหลดได้จาก **[หน้าของ Darkrooms](https://github.com/HNGSeries/Darkrooms-app/releases/latest)** (repo ของตัวเอง ไฟล์จะได้ไม่ปนกับของกล้อง)

| คอมของคุณ | ไฟล์ | เปิดยังไง |
|---|---|---|
| **Windows 10 / 11** | `Darkrooms-windows-x64.zip` | แตกไฟล์ เปิดโฟลเดอร์ `Darkrooms` แล้วเปิด `Darkrooms.exe` (ไอคอนสีส้ม Windows มักแสดงชื่อแค่ `Darkrooms` ไม่มี `.exe`) |
| **Mac ชิป Apple silicon** (M1 ขึ้นไป) | `Darkrooms-macos-apple-silicon.zip` | แตกไฟล์ ลาก `Darkrooms.app` ไปไว้ใน Applications แล้วเปิด |
| **Mac ชิป Intel** | `Darkrooms-macos-intel.zip` | เหมือนกัน |

ขนาดประมาณ 45 MB สำหรับ Windows และ 30 MB สำหรับ Mac

**ครั้งแรกที่เปิด** Darkrooms ยังไม่ได้ sign กับ Microsoft หรือ Apple คอมจึงถามก่อน
**Windows:** *More info* → *Run anyway* **Mac:** *System Settings → Privacy & Security* เลื่อนลงไปกด *Open Anyway*
(macOS 14 ลงไป: คลิกขวาที่โปรแกรม → *Open*) ถ้ายังเปิดไม่ได้ ใช้ `xattr -dr com.apple.quarantine "/Applications/Darkrooms.app"`
Windows Security เคยมองว่า Darkrooms 0.1.1 เป็นโทรจัน (`Trojan:Win32/Bearfoos.B!ml`)
ซึ่งเป็นการเดาของโมเดล machine learning และแจ้ง Microsoft ไปแล้วว่าผิด ([#152](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/152))

**อัปเดตตัวเอง** มีเวอร์ชันใหม่จะขึ้นบอกที่แถบบน กดดูได้ว่ามีอะไรใหม่ แล้วกดครั้งเดียวก็ติดตั้ง
เก็บโปรแกรมไว้ในที่ที่เขียนได้ (Mac: ใน Applications)

---

## คำถามที่พบบ่อย (FAQ)

**ปลอดภัยกับกล้องไหม และต้องรอก่อนถอดการ์ด SD ไหม?**
Magic Lantern รันจากการ์ด SD ไม่ได้แก้เฟิร์มแวร์กล้องแบบถาวร ถ้าเปิดกล้องไม่ขึ้นตอนใส่การ์ด ให้ถอดแบตและการ์ดออก กล้องจะกลับมาเปิดได้ปกติ ทุกครั้งที่จะถอดการ์ด: ปิดกล้อง เปิดฝาช่องการ์ด แล้วรอให้ไฟการ์ดกะพริบแล้วดับก่อน (หรือรอ **5 วินาที** แม้ไฟไม่กะพริบ) เพราะการเปิดฝาจะปลุกเฟิร์มแวร์ Canon ชั่วครู่ ถ้าดึงการ์ดออกเร็วกว่านั้น กล้องอาจค้างและกินแบต (ถอดแบตออกแล้วใส่กลับก็กลับมาเปิดได้) แต่ก็เป็นซอฟต์แวร์บนกล้องที่ใช้ตามความเสี่ยงของคุณเอง ชาร์จแบตให้เต็ม และอย่าลองระหว่างงานถ่ายจริง

**ถอนการติดตั้งและกลับไปใช้กล้อง Canon แบบเดิมยังไง?**
ฟอร์แมตการ์ดในกล้อง ถ้าไม่ให้กล้องมองหา Magic Lantern อีกเลย ให้รัน `ML-SETUP.FIR` อีกครั้งจาก *Firmware ver.* แล้วเลือกลบ boot flag

- **EOS 1300D:** ต่อกล้องกับ `mlinstall` แล้วเลือก **Disable Boot Disk** แทน
- **EOS M2:** **ห้ามฟอร์แมตการ์ด** (การ์ดต้องเก็บ boot flag ไว้ และใน zip ของ M-Film ไม่มี `ML-SETUP.FIR`) ให้ลบ `autoexec.bin` กับโฟลเดอร์ `ML` ออกจากการ์ด ถ้าจะกลับไปใช้ Magic Lantern ตัวเดิมก่อนลง M-Film ให้ก๊อปไฟล์ที่สำรองไว้ตอนติดตั้งกลับลงไป

ดูขั้นตอนเต็มได้ที่ [TESTING.md — Remove it](TESTING.md#4-remove-it)

**ล้างในกล้อง กับล้างใน Darkrooms บนคอม ต่างกันยังไง?**
ทั้งสองแบบใช้ขั้นตอนการล้างและตารางสีเดียวกัน ม้วนเดียวกันจึงได้สีตรงกัน และไฟล์ RAW ยังอยู่บนการ์ดครบไม่ว่าจะล้างแบบไหน

- **ห้องมืดในกล้อง:** ใช้ฟรีไม่จำกัด ไม่ต้องใช้คอม แต่ช้ากว่า กินแบตกล้อง และล้างได้สูงสุด **2592 × 1728 (4.5 MP)** บนกล้อง 18 MP
- **Darkrooms (มีตัว S):** โปรแกรมล้างบนคอมของ M-Film สำหรับ Windows และ macOS (**คนละตัวกับแอปแต่งรูป "Darkroom"**) ล้างเร็ว ได้เต็มความละเอียดของ RAW (**5184 × 3456 / 18 MP** บนกล้อง 18 MP) พร้อม EXIF และ contact sheet ใช้ฟรี **วันละ 2 ม้วน** (ม้วนละไม่เกิน 36 รูป) ด้วยบัญชี Google หรือใช้ไม่จำกัดด้วย Darkrooms Full

โหลดตรงได้ที่นี่: **[Darkrooms (มีตัว S) — เวอร์ชันล่าสุด](https://github.com/HNGSeries/Darkrooms-app/releases/latest)**

**EOS M กดชัตเตอร์ไม่ลง ทำยังไงดี?**
ตั้งแต่ 0.2 เป็นต้นไป M-Film ไม่ได้ล็อกชัตเตอร์เอง ([#83](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/83)) วิธีแก้ขึ้นกับเลนส์ที่ใช้:

- **เลนส์มือหมุนหรือเลนส์ผ่านอะแดปเตอร์:** ในเมนูของ Canon ไปที่ *Custom Functions (C.Fn)* → *Release shutter w/o lens* → *Enable* ถ้าไม่เปิดไว้ EOS M จะไม่ลั่นชัตเตอร์กับเลนส์ที่กล้องมองไม่เห็น
- **เลนส์ EF-M ซูมที่มี IS** (18-55, 11-22, 55-200): เป็นบั๊กชัตเตอร์ของ Magic Lantern บน EOS M ที่รู้กันมานานกับเลนส์กลุ่มนี้ มักเจอกับการ์ดใหญ่กว่า 32 GB ขณะกล้องเปิดอยู่ ให้กดปุ่มปลดเลนส์ หมุนเลนส์คลายออกเล็กน้อยแล้วใส่กลับเข้าที่ ชัตเตอร์จะกดได้จนกว่าจะปิดกล้อง หรือกดชัตเตอร์ 3 ครั้งติดกันหลังเปิดกล้อง ใช้การ์ด 32 GB หรือเล็กกว่ามักเลี่ยงอาการนี้ได้
- **โฟกัสอัตโนมัติ:** ตอนใส่ฟิล์ม กล้องจะตั้ง ISO ตามฟิล์ม ถ้าเป็นฟิล์ม ISO ต่ำในที่มืด กล้องอาจหาโฟกัสไม่เจอ และจะไม่ลั่นชัตเตอร์จนกว่าจะโฟกัสได้ ลองในที่สว่างดูสักครั้ง

ยังกดไม่ลงอีก? แจ้งใน [#83](https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/83) ว่าใช้เลนส์อะไร M-Film เวอร์ชันไหน ถอดการ์ดออกแล้วชัตเตอร์ลั่นไหม และแนบไฟล์ `ML/FILMROLL.LOG` จากการ์ด

---

## ทำต่อยอด

- **มีกล้องรุ่นในตาราง?** [TESTING.md](TESTING.md): ลองแล้วบอกผล รุ่นนั้นจะได้ขึ้นเป็น ✅
- **กล้องรุ่นอื่น?** [PORTING.md](PORTING.md) บอกว่าส่วนไหนย้ายได้ง่าย (หน้าจอ Film OS)
  ส่วนไหนต้องทำใหม่ทุกรุ่น (ส่วนที่ต่อกับ Magic Lantern) และควรเริ่มยังไง
- **เจอปัญหา?** [แจ้งใน issues](../../issues/new/choose) แล้วแปะสิ่งที่ขึ้นในไอคอนเฟือง →
  *What does the computer see?*
- **ทุกหน้าจอ ทุกปุ่ม และวิธีทำงานข้างใน:** [คู่มือในกล้อง](docs/MANUAL.th.md)
- **ฟิล์ม** (ค่าฟิล์ม, รายการ LUT) อยู่ใน [`ml-dev/films/`](ml-dev/films/) build กล้องจะอบลงการ์ดให้
- **Darkrooms** โปรแกรมบนคอม เป็นโปรแกรมปิดซอร์ส ไม่ได้อยู่ใน repo นี้

## สนับสนุน

ส่วนในกล้องของ M-Film ใช้ฟรีและจะฟรีตลอดไป ถ้าได้ม้วนที่ชอบ
**[เลี้ยงกาแฟผู้พัฒนาได้ที่นี่ ☕](https://buy.stripe.com/7sY14p8d93QE5Ny5M58so02)**

เวอร์ชันใหม่และม้วนที่คนถ่ายด้วย M-Film โพสต์ที่
[Instagram](https://www.instagram.com/mfilm.official/), [Threads](https://www.threads.com/@mfilm.official)
และ [X](https://x.com/mfilm_official)

## License

M-Film สร้างโดย **HNGSeries** ต่อยอดจาก [Magic Lantern](https://www.magiclantern.fm/)

repo นี้ใช้ GPL-2.0 ([LICENSE](LICENSE)) เพราะส่วนในกล้องต่อยอดจาก Magic Lantern
Darkrooms (โปรแกรมบนคอม) เป็นโปรแกรมแยก ปิดซอร์ส ใช้สัญญาอนุญาตของตัวเอง ตารางสีของฟิล์ม 53 แบบดัดแปลงจากของ
Pat David และอีก 20 แบบมาจาก spektrafilm ของ Andrea Volpato ทั้งสองเป็น CC BY-SA 4.0 ไม่ใช่ GPL-2.0 ตารางเหล่านี้ ฟอนต์ และส่วนอื่นๆ: [THIRD_PARTY.md](THIRD_PARTY.md) ไม่มีส่วนเกี่ยวข้องกับ Canon, Kodak, Fujifilm หรือผู้ผลิตฟิล์มรายใด ชื่อและหน้าตากล่องฟิล์มเป็นเครื่องหมายการค้าของเจ้าของ ใช้เพียงเพื่อบอกว่าฟิล์มแต่ละแบบเลียนแบบฟิล์มอะไร
