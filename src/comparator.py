import re
from collections import defaultdict

# Function to parse "my results" format
def parse_my_results(line):
    pattern = r"frameNo:\s*(\d+);\s*((?:\d+:\d+/\d+\s*)+)"
    match = re.match(pattern, line)
    if match:
        frame_no = int(match[1])  # Frame number
        instrument_data = match[2].strip().split()
        
        instruments = {}
        for entry in instrument_data:
            instrument_id, value = entry.split(":")
            numerator, denominator = value.split("/")
            instruments[int(instrument_id)] = (int(numerator), int(denominator))
        
        return frame_no, instruments
    else:
        return None, None

# Function to parse the result line and extract frame number, instrument_id, numerator, denominator
def parse_line(line):
    pattern = r"(\d+)\s+(\d+)\s+(\d+)\s+((?:\d+:\d+/\d+\s*)+)"
    match = re.match(pattern, line)
    if match:
        frame_no = int(match[1])  # Frame number
        instrument_data = match[4].strip().split()
        
        instruments = {}
        for entry in instrument_data:
            instrument_id, value = entry.split(":")
            numerator, denominator = value.split("/")
            instruments[int(instrument_id)] = (int(numerator), int(denominator))
        
        return frame_no, instruments
    else:
        return None, None

# Function to compare two result files and find first differences
def compare_files(my_results_file, actual_results_file):
    # Read the two result files
    with open(my_results_file, 'r') as f:
        my_results = f.readlines()
    
    with open(actual_results_file, 'r') as f:
        actual_results = f.readlines()
    
    # Create dictionaries to store parsed results by frame number
    my_data = defaultdict(dict)
    actual_data = defaultdict(dict)
    
    # Parse both result files
    for line in my_results:
        frame_no, instruments = parse_line(line)
        if frame_no:
            my_data[frame_no] = instruments
    
    for line in actual_results:
        frame_no, instruments = parse_line(line)
        if frame_no:
            actual_data[frame_no] = instruments
    
    # Compare and find the first differences
    first_diff_frames = defaultdict(lambda: None)
    
    for frame_no in sorted(my_data.keys() | actual_data.keys()):
        my_instruments = my_data.get(frame_no, {})
        actual_instruments = actual_data.get(frame_no, {})
        
        # Compare instruments in this frame
        for instrument_id in my_instruments.keys() | actual_instruments.keys():
            my_vwap = my_instruments.get(instrument_id, (None, None))
            actual_vwap = actual_instruments.get(instrument_id, (None, None))
            
            if my_vwap != actual_vwap:
                if first_diff_frames[instrument_id] is None:
                    first_diff_frames[instrument_id] = frame_no
    
    # Print the first frame where differences occur for each instrument
    for instrument_id, frame_no in first_diff_frames.items():
        if frame_no:
            print(f"Instrument {instrument_id} first differs at frame {frame_no}")
        else:
            print(f"Instrument {instrument_id} has no differences.")
    
# Example usage
my_results_file = 'f.txt'  # Replace with your results file path
actual_results_file = 'res.txt'  # Replace with actual results file path

compare_files(my_results_file, actual_results_file)
