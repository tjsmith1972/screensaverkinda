import random
import time
import shutil

# Get the size of the terminal window
COLUMNS, ROWS = shutil.get_terminal_size()

# Define the characters to use
CHARS = 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!@#$%^&*()_+-=[]{};:"|,./<>?`~'

# Create an array to hold the state of each column
columns = [0] * COLUMNS

def main():
    """Main function to run the Matrix digital rain effect."""
    try:
        # Hide the cursor for a cleaner look
        print('\033[?25l', end='')
        
        while True:
            # Create a string for each row
            line = []
            for i in range(COLUMNS):
                # If the column is at the top of the screen, there's a chance a new stream will start
                if columns[i] == 0:
                    if random.random() < 0.95:  # Adjust this value to change the density of the rain
                        line.append(' ')
                    else:
                        columns[i] = ROWS
                        line.append(random.choice(CHARS))
                else:
                    # Print a random character in green
                    line.append('\033[32m' + random.choice(CHARS) + '\033[0m')
                    columns[i] -= 1

            print(''.join(line), end='\r')
            time.sleep(0.05) # Adjust this value to change the speed of the rain

    except KeyboardInterrupt:
        # Restore the cursor and exit gracefully on Ctrl+C
        print('\033[?25h', end='')
        print('\nExiting Matrix simulation.')

if __name__ == '__main__':
    main()