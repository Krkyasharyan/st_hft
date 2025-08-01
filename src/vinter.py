def zigzag_encode(n):
    """Encodes an integer using ZigZag encoding."""
    return (n << 1) ^ (n >> 63)

def encode_varint(value):
    """Encodes a number as varint (protobuf-style)."""
    result = []
    
    while value > 0x7F:
        result.append((value & 0x7F) | 0x80)  # Get 7 bits, set MSB to 1
        value >>= 7
    
    result.append(value & 0x7F)  # Last byte without MSB
    
    return bytes(result)

def encode_vint(value):
    """Encodes a signed integer into a vint (ZigZag + varint)."""
    # First, ZigZag encode the signed integer
    zigzag_value = zigzag_encode(value)
    # Then, varint encode the ZigZagged value
    return encode_varint(zigzag_value)

def print_hex_encoded_vint(value):
    """Prints the hex dump of the VINT encoding for a given number."""
    encoded = encode_vint(value)
    print(f"Value {value} encoded as VINT: {encoded.hex()}")

# Example: encode a signed integer
number = int(input("Enter a number to encode as VINT: "))
print_hex_encoded_vint(number)
