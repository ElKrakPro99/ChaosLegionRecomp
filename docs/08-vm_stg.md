# VM del STG (Bytecode de Chaos Legion)

## Descripción general
El bytecode STG (en el `.GCS`) es un **lenguaje de scripting interpretado**. El motor original tiene una **VM propia** para ejecutarlo.

## Estructura de la VM

### Dispatcher (FUN_0050b120)
```c
undefined4 FUN_0050b120(int param_1)  // param_1 = estado de la VM
{
  byte *cursor;
  for (cursor = *(byte**)(param_1 + 8);  // program counter
       cursor != 0;
       cursor = (byte*)(*(code**)(&PTR_LAB_0060488c)[*cursor])(param_1, cursor)) {
       //                        ^^^^^^^^^^^^^^^^^^^^^^^^^^^^
       //                        Jump table (100 opcodes)
  }
  return 0;
}

omponentes
Componente	En el código	Descripción
Program Counter	*(byte**)(state + 8)	Cursor al bytecode actual
Fetch	*cursor	Lee el opcode (1 byte)
Decode	(&PTR_LAB_0060488c)[*cursor]	Indexa la jump table
Execute	handler(state, cursor)	Llama al handler del opcode
Advance	return_value	Handler devuelve nuevo cursor
Halt	return_value == 0	Si devuelve 0, para la VM
Jump table (PTR_LAB_0060488c)

    Dirección: 0x0060488c

    Entradas: 100 (0x00-0x63)

    Cada entrada: 4 bytes (dword) = dirección del handler

Opcodes conocidos
Handlers decodificados manualmente
Opcode	Handler	Tamaño	Nombre	Semántica
0x00, 0x03, 0x0C-0x0F, 0x16, 0x2F, 0x30	LAB_00509e80	4 B	NOP	return cursor + 4
0x04	FUN_00509f00	4 B	WAIT_UNTIL	Lee uint16 en +2, espera hasta que var >= valor
0x05	FUN_00509f60	4 B	WAIT_FOR	Lee uint16 en +2, espera N frames
0x06	FUN_00509fd0	4 B	SET_VAR	var[idx] = value
0x07	FUN_0050a020	4 B	ADD_VAR	var[idx] += value
0x08	LAB_0050a080	8 B	IF	Condicional con salto (6 modos de comparación)
0x09	FUN_0050a120	8 B	IF_VAR	Condicional con timeout
0x0A	FUN_00509e90	1 B	END	return 0 (para la VM)
0x0B	FUN_00509ea0	4 B	CALL_OFFSET	Carga offset 24-bit + fixup
0x18	LAB_0050a570	4 B	START_ANIM	Inicia secuencia de animación
0x19	FUN_0050a5a0	4 B	STOP_ANIM	Detiene animación
0x20	LAB_0050a920	12 B	SPAWN	Configura posición de spawn
0x22	FUN_0050a350	8 B	IF_2	Condicional (segundo tipo)
0x2A	FUN_0050ab70	4 B	EFFECT	Efecto de render (screen shake)
0x31	LAB_0050adb0	4 B	SET_FLAG	Set flag de puerta
Opcode 0x20 (SPAWN) — Formato completo
c

int LAB_0050a920(undefined4 state, uint cursor)
{
  uint8_t slot = *(uint8_t*)(cursor + 1);  // slot de spawn (0-255)
  float pos_x = *(float*)(cursor + 4);     // posición X
  float pos_z = *(float*)(cursor + 8);     // posición Z
  
  DAT_00ad9248[slot] = pos_x;  // array de posiciones X
  DAT_00ad924c[slot] = pos_z;  // array de posiciones Z
  DAT_00ad92c8[slot] = 0;      // flag de "listo para spawnear"
  
  return cursor + 12;
}

Tamaño: 12 bytes.
Semántica: configura la posición de un spawn en la cola global. NO crea la entidad directamente.
Cómo parsear el bytecode correctamente
Problema

El bytecode NO es lineal. Tiene:

    Sub-bloques separados por 0x00 00 00 00.

    Saltos condicionales.

    Subrutinas (CALL).

    Waits que paran la VM.

Solución: Simular la VM
cpp

struct VMState {
    const uint8_t* cursor;
    uint8_t vars[256] = {0};  // DAT_00ad93ce
    bool halted = false;
    int frameCounter = 0;
};

void ExecuteVM(VMState& vm, Stage& stage) {
    while (!vm.halted) {
        uint8_t opcode = *vm.cursor;
        
        switch (opcode) {
            case 0x00: case 0x03: case 0x0C: case 0x0D:
            case 0x0E: case 0x0F: case 0x16: case 0x2F:
                vm.cursor += 4;  // NOP
                break;
                
            case 0x05: {  // WAIT_FOR
                uint16_t frames = *(uint16_t*)(vm.cursor + 2);
                if (vm.frameCounter < frames) {
                    vm.frameCounter++;
                    return;  // esperar
                }
                vm.frameCounter = 0;
                vm.cursor += 4;
                break;
            }
            
            case 0x06: {  // SET_VAR
                uint8_t idx = vm.cursor[1];
                uint8_t val = vm.cursor[2];
                vm.vars[idx] = val;
                vm.cursor += 4;
                break;
            }
            
            case 0x20: {  // SPAWN
                uint8_t slot = vm.cursor[1];
                float x = *(float*)(vm.cursor + 4);
                float z = *(float*)(vm.cursor + 8);
                stage.QueueSpawn(slot, x, z);
                vm.cursor += 12;
                break;
            }
            
            case 0x0A:  // END
                vm.halted = true;
                return;
                
            default:
                vm.cursor += 4;  // opcode desconocido
                break;
        }
    }
}

Script de Ghidra para extraer todos los handlers

Ver tools/extract_stg_vm.py. Ejecuta el script en Ghidra para obtener la tabla completa de los 100 opcodes.