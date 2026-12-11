# eviews-helper

## About

Helper ini membuat copy tabel dari EViews di Wine bisa di-paste ke browser Linux dengan tampilan sama persis. Ia bekerja untuk copy dari aplikasi Wine mana pun yang menghasilkan format EMF, jadi tidak terikat pada satu file penelitian atau satu versi EViews.

## Problem

EViews yang berjalan di Wine hanya menerbitkan clipboard dalam format WCF_ENHMETAFILE dan format privat OLE. Buktinya terlihat dari perintah `wl-paste --list-types` setelah copy, karena tidak ada text/plain, text/html, atau image di daftar itu. Firefox dan Google Docs hanya menerima tipe standar web, sehingga hasil paste selalu kosong.

Data aslinya sebenarnya utuh. EMF hasil copy terukur sekitar 50 kilobyte dan header-nya valid, jadi yang putus hanyalah penerjemahan format di batas clipboard terakhir.

## Key of success

Kunci keberhasilan ada tiga. Pertama, root cause dibuktikan dengan pengukuran clipboard, bukan asumsi. Kedua, EMF dirender oleh GDI milik Wine sendiri lewat PlayEnhMetaFile, sehingga hasil render sama dengan yang digambar EViews. Ketiga, jembatan hanya memicu pada tipe WCF_ENHMETAFILE, sehingga perilaku copy normal lain tidak diganggu.

## How it works

Script `eviews-clip-bridge.sh` memeriksa clipboard Wayland tiap 0,7 detik. Bila tipe WCF_ENHMETAFILE muncul, isinya disimpan sebagai file EMF sementara di /tmp. Program `emf2png.exe.so` lalu merender EMF itu menjadi PNG pada skala 3 dengan GDI Wine. PNG kemudian ditaruh kembali ke clipboard sebagai image/png memakai wl-copy, sehingga Ctrl+V di browser langsung menempelkan gambar tabel.

Script `eviews-autorun.sh` menjadi supervisor agar bridge tidak jalan terus. Ia menyalakan bridge hanya saat proses Windows bernama pola EViews terdeteksi, dan mematikannya saat EViews ditutup. Deteksi memakai pola nama proses, bukan path instalasi, sehingga pindah versi atau pindah prefix Wine tidak merusak tool ini.

## How to reproduce

1. Pasang dependensi sistem: `wine`, `winegcc`, dan `wl-clipboard`.
2. Build helper dengan perintah `winegcc -o emf2png.exe emf2png.c -lgdiplus -lgdi32`. Jalankan selalu `emf2png.exe.so`, bukan wrapper `emf2png.exe`, karena wrapper shell winegcc terbukti kadang keluar dengan kode 3 tanpa output.
3. Jalankan `./install-autorun.sh` satu kali. Script ini mengaktifkan service user systemd, dan aman dijalankan ulang setelah repo dipindah.
4. Buka EViews, lalu copy tabel dengan As displayed. Tunggu sekitar 3 detik, lalu paste di Google Docs.
5. Uji cepat tanpa browser memakai `./test_clipboard.sh` setelah copy. Hasil PASS berarti clipboard sudah menyediakan image/png.
6. Untuk berhenti sementara memakai `systemctl --user stop eviews-helper-autorun.service`. Untuk berhenti total dan mematikan auto-run memakai `systemctl --user disable --now eviews-helper-autorun.service`.

## How to debug

Cek daftar tipe clipboard dengan `wl-paste --list-types` tepat setelah copy, sebelum paste apa pun. Bila daftar hanya berisi WCF_ENHMETAFILE, berarti bridge belum mengonversi. Cek status supervisor dengan `systemctl --user status eviews-helper-autorun.service`, dan cek proses bridge dari file pid di /tmp. Log bridge ada di `/tmp/eviews-clip-bridge.log`, dan uji render manual memakai `wine emf2png.exe.so` pada file EMF hasil `wl-paste --type WCF_ENHMETAFILE`.

## What points need to know

- Clipboard asli EMF tergantikan oleh PNG setelah konversi. Copy ulang di EViews kapan pun bila butuh menyalin lagi, karena bridge mereset penanda hash saat EMF tidak ada.
- Angka mode Using highest precision bisa melebar melewati kolom di dalam EMF itu sendiri. Itu perilaku data sumber dari EViews, dan di Windows pun tampilannya sama.
- Render memakai latar putih, sesuai latar dokumen tujuan pada umumnya.
- Jangan commit file biner hasil build atau materi penelitian pribadi. Keduanya sudah dicakup oleh .gitignore.
