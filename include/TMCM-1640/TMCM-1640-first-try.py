import serial
import time

class Motor:
    def __init__(self, polnumber, max_rpm, max_current, control):
        self.polnumber = polnumber
        self.max_rpm = max_rpm
        self.max_current = max_current
        self.control = control
    
    def set_speed(self, set_rpm, direction, ser):
        if direction == "right":
            send_message_usb(1, 1, 2, 0, set_rpm, ser) # oder 1,1,0 
        if direction == "left" :
            send_message_usb(1, 2, 2, 0, set_rpm, ser) # 1 2 0 falls es nicht geht
    def get_speed(self, ser):
        send_message_usb(1, 6, 3, 0, 0, ser)
    def set_position(self, set_pos, ser):
        send_message_usb(1, 4, 0, 0, set_pos, ser)    #MVP - Move to target position
    def get_position(self, ser):
        send_message_usb(1, 6, 1, 0, 0, ser)    #GAP - Get Axis Parameter in dem Fall motor pos
    def stop(self, ser):
        send_message_usb(1, 3, 0, 0, 0, ser)
    def set_max_current(self, current, ser):
        send_message_usb(1, 5, 6, 0, current, ser)
    def get_current(self, ser):
        send_message_usb(1, 6, 150, 0, 0, ser)
    def get_voltage(self, ser):
        send_message_usb(1, 6, 151, 0, 0, ser)
    def get_temperature(slef, ser):
        send_message_usb(1, 6, 152, 0, 0, ser)
    def set_poles(self, polnumber, ser):
        send_message_usb(1, 5, 253, 0, polnumber, ser)
    def get_poles(self, ser):
        send_message_usb(1, 6, 253, 0, 0, ser)

#   Tabelle für Control Command Numbers: (2nd number in the send_message)
#   Rotate to Right (ROR):          1
#   Rotate to Left (ROL):           2
#   Motor Stop (MST):               3
#   Move to Position (MVP):         4
#   Set Axis Parameter (SAP):       5
#   Get Axis Parameter (GAP):       6
#   Store Axis Parameter (STAP):    7       (into EEPROM)
#   Set Global Parameter (STGP):    10

def calculate_checksum(command: bytes) -> bytes:
    checksum = command[0]
    for i in range(1, 8):
        checksum += command[i]
    return bytes([checksum & 0xFF])  # Ensure 8-bit checksum

def calculate_reply_checksum(reply: bytes) -> bool:
    if len(reply) != 9:
        return False
    checksum = sum(reply[:8]) & 0xFF  # Sum first 8 bytes (reply address, module address, status, command number, value)
    return checksum == reply[8]  # Compare with received checksum

def format_bytes(data: bytes) -> str:
    return ' '.join(f"{b:02X}" for b in data)

# Status code meanings
STATUS_CODES = {
    100: "Successfully executed, no error",
    101: "Command loaded into TMCL program EEPROM",
    1: "Wrong checksum",
    2: "Invalid command",
    3: "Wrong type",
    4: "Invalid value",
    5: "Configuration EEPROM locked",
    6: "Command not available"
}



def send_message_usb(slave, command_number, type_num, motor, value, ser):
    # module address (only for USB), variable (command number), type (the number in the big table), motor or bank num, value 
    # Value is 4 bytes, MSB first (big-endian)
    value_bytes = value.to_bytes(4, byteorder='big')
    frame = bytes([
        slave,           # Module address (USB only)
        command_number,  # Command number (variable)
        type_num,        # Type number
        motor,           # Motor or Bank number
        value_bytes[0],  # Value (4 bytes, MSB first)
        value_bytes[1],
        value_bytes[2],
        value_bytes[3] 
    ])
    checksum = calculate_checksum(frame)
    frame += checksum

    print(f"Sende:   {format_bytes(frame)}")
    ser.write(frame)

    response = ser.read(9)  # Expect 9-byte response
    if response:
        print(f"Antwort: {format_bytes(response)}")
        if len(response) == 9 and calculate_reply_checksum(response):
            status = response[2]
            value_bytes = response[4:8]
            val = int.from_bytes(value_bytes, byteorder='big')
            status_meaning = STATUS_CODES.get(status, f"Unknown status code: {status}")
            print(f"Status: {status} - {status_meaning}\n")
            if status == 100:  # Only print value if successful
                print(f"Wert im Register: {val}\n")
        else:
            print("Fehler: Ungültige Antwort oder Prüfsumme\n")
    else:
        print("Keine Antwort erhalten\n")


def main():
    ser = serial.Serial(
        port='/dev/ttyACM0',
        baudrate=9600,
        bytesize=8,
        parity='N',
        stopbits=1,
        timeout=1,
    )

    ser.reset_input_buffer()
    ser.reset_output_buffer()

    Faulhaber = Motor(2, 12000, 8, "USB")

    Faulhaber.set_speed(1000, 'right', ser)
    Faulhaber.set_poles(2, ser)
    Faulhaber.get_poles(ser)

    #Umdrehungen: 1000/60 Hz  -> 97 Steps
    #   16.667 Umdrehungen = 97 Steps
    #   0.17182 U = 1 Steps
    #   61,85° / Steps 

    while(1):
        time.sleep(1)
        Faulhaber.get_speed(ser)
        Faulhaber.get_position(ser)
        Faulhaber.get_current(ser)
        Faulhaber.get_voltage(ser)
        Faulhaber.get_temperature(ser)

if __name__ == "__main__":
    main()