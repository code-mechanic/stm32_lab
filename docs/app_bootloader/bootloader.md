# Bootloader

## **What a Bootloader Is**

- A bootloader is a small, standalone piece of firmware stored in a reserved region of memory on a microcontroller or embedded device.

- It operates separately from the main application firmware, with each having its own `main` function and memory region.

- On power-on or reset, the bootloader executes first, runs its initialization code, and then hands control over to the main application—similar to how a PC's BIOS runs before booting into Windows.

## **Primary Purpose: Firmware Updates**

- Bootloaders let you update firmware on devices already deployed in the field without specialized programming hardware or physical access.

- Updates can be delivered over wired connections, wirelessly via Over-the-Air (OTA) updates, or through an end-user application.

- Using multiple memory slots (like iOS and Android smartphones), a device downloads the new firmware into an inactive slot, restarts, and boots from the updated slot.

## **Additional Uses**

- **Recovery Mode:** If an update introduces a critical bug or corrupts the main firmware, the bootloader can revert to a working state. It boots from a dedicated memory slot storing either the original factory firmware (similar to a smartphone's Factory Restore) or the last known stable version.

- **Security:** Bootloaders protect devices from tampering and unauthorized access by ensuring only authorized personnel or devices can perform firmware updates.
