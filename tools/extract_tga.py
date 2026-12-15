import struct

with open("p000.cpc", "rb") as f:
    data = f.read()

footer_offset = data.find(b"TRUEVISION-XFILE")
print(f"Footer encontrado en: 0x{footer_offset:X}")

data_end = footer_offset
width = 512
height = 512
bpp = 32

image_size = width * height * (bpp // 8)
data_start = data_end - image_size

if data_start < 0:
    print(f"Error: data_start ({data_start}) es negativo.")
    exit(1)

print(f"Datos: 0x{data_start:X} - 0x{data_end:X} ({image_size} bytes)")

image_data = data[data_start:data_end]

# Header TGA de 18 bytes: <BBBHHBHHHHBB
# 12 argumentos: 
#   ID (1), ColorMapType (1), ImageType (1), 
#   CM_First (2), CM_Length (2), CM_Depth (1),
#   X_Origin (2), Y_Origin (2), Width (2), Height (2),
#   BPP (1), Descriptor (1)
header = struct.pack("<BBBHHBHHHHBB",
    0,      # ID length
    0,      # Color map type
    2,      # Image type (2 = uncompressed RGB)
    0,      # CM_First (2 bytes)
    0,      # CM_Length (2 bytes)
    0,      # CM_Depth (1 byte)
    0,      # X origin (2 bytes)
    0,      # Y origin (2 bytes)
    width,  # Width (2 bytes)
    height, # Height (2 bytes)
    bpp,    # Bits per pixel (1 byte)
    0x20    # Descriptor (1 byte)
)

with open("p000_extracted.tga", "wb") as f:
    f.write(header)
    f.write(image_data)

print("TGA guardado como p000_extracted.tga")