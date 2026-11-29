#include "Chip8.hpp"
#include<fstream>
#include<filesystem>
#include<memory>
#include<iostream>


Chip8::Chip8() : m_randGen(std::chrono::system_clock::now().time_since_epoch().count()), m_pc(START_ADDRESS), m_index(0),
m_opcode(0), m_sp(0), m_drawFlag(false)
{
	m_randVal = std::uniform_int_distribution<uint16_t>(0, 255);

	// clear the display
	for (int i = 0; i < 64*32; ++i) {
		m_video[i] = 0;
	}

	// Clear the stack, keypad, and V registers
	for (int i = 0; i < 16; ++i) {
		m_stack[i] = 0;
		m_keypad[i] = 0;
		m_reg[i] = 0;
	}

	// Clear memory
	for (int i = 0; i < 4096; ++i) {
		m_mem[i] = 0;
	}

	// load fontset into memory.
	for (int i = 0; i < FONTSET_SIZE; i++)
	{
		m_mem[i + FONTSET_ADDRESS] = m_fontset[i];
	}


}

void Chip8::loadROM(const char* fileName)
{
	std::vector<char> buffer;
	uintmax_t size = 0;
	try 
	{
		std::ifstream file(fileName, std::ios::binary);

		if (!file) {
			std::cerr << "Error opening file for reading.";
			;
		}
		if (file.is_open())
		{
			size = std::filesystem::file_size(fileName);
			buffer.resize(size);

			file.read(buffer.data(), size);
			file.close();
		}
	}

	catch (std::filesystem::filesystem_error e)
	{
		std::cerr << "Error with reading file: " << e.what() << std::endl;

	}

	// load buffer to memory
	for (int i = 0; i < size; i++ )
	{
		m_mem[START_ADDRESS + i] = buffer[i];
		//std::cout << buffer[i] << std::endl;
	}
	

}

void Chip8::emulateCycle()
{
	// fetch opcode from memory pointed by the program counter (pc)
	m_opcode = (m_mem[m_pc] << 8) | m_mem[m_pc + 1];
	// shift to the right 12 to get the first four bits, which are the first part of the instruction.
	uint8_t first = m_opcode >> 12;
	uint16_t nnn = m_opcode & 0x0FFF;

	uint8_t regVal;
	uint8_t val;
	uint8_t regIndex;
	uint8_t x;
	uint8_t y;
	uint8_t res;
	uint8_t nn8;
	uint16_t nn16;
	uint8_t lsb;
	uint8_t msb;
	uint8_t last;
	uint8_t mask;
	uint8_t height;
	uint8_t xx;
	uint8_t yy;
	uint8_t xPos;
	uint8_t yPos;
	bool keyPressed;


	switch (first)
	{
		case 0x0:
			if (m_opcode == 0x00E0)
			{
				for (auto& pixel : m_video)
				{
					pixel = 0;
				}
				m_drawFlag = true;
				incPC();
				
			}
			else if (m_opcode == 0x0EE)
			{
				// return from a subroutine
				// stack pointer points to the next empty location, so it gets decremented first before reading.
				m_sp--;
				m_pc = m_stack[m_sp];
				incPC();
				
			}
			break;
			
		case 0x1:
			// jump to nnn
			m_pc = nnn;
			break;

		case 0x2:
			// call subroutine at nnn
			m_stack[m_sp] = m_pc;
			m_sp++; // point to the next free location.
			m_pc = nnn;
			break;

		case 0x3:
			// 3xkk
			// skip instruction if reg x == kk
			
			regVal = m_reg[(m_opcode & 0x0F00) >> 8];
			val = m_opcode & 0x00FF;

			if (regVal == val)
			{
				incPC();
			}

			incPC();
			break;

		case 0x4:
			// skip instruction if reg x != kk
			regVal = m_reg[(m_opcode & 0x0F00) >> 8];
			val = m_opcode & 0x00FF;

			if (regVal != val)
			{
				incPC();
			}

			incPC();
			break;

		case 0x5:
			// 5xy0
			// skip instruction if regX == rexY
			x = m_reg[(m_opcode & 0x0F00) >> 8];
			y = m_reg[(m_opcode & 0x00F0) >> 4];

			if (x == y)
			{
				incPC();
			}

			incPC();
			break;

		case 0x6:
			//6xkk
			// set reg x to value kk
			regIndex = (m_opcode & 0x0F00) >> 8;
			m_reg[regIndex] = m_opcode & 0x00FF;
			incPC();
			break;

		case 0x7:
			// 7xkk
			// add kk to reg x
			regIndex = (m_opcode & 0x0F00) >> 8;
			m_reg[regIndex] += m_opcode & 0x00FF;
			// @todo overflow?
			incPC();
			break;

		case 0x8:
			last = m_opcode & 0x000F;
			switch (last)
			{
				case 0:
					// 8xy0
					// set reg x to reg y
					x = (m_opcode & 0x0F00) >> 8;
					y = (m_opcode & 0x00F0) >> 4;
					m_reg[x] = m_reg[y];
					incPC();
					break;

				case 1:
					// set rx to rx or ry
					x = (m_opcode & 0x0F00) >> 8;
					y = (m_opcode & 0x00F0) >> 4;
					
					m_reg[x] |= m_reg[y];
					incPC();
					break;

				case 2:
					// set rx to rx and ry
					x = (m_opcode & 0x0F00) >> 8;
					y = (m_opcode & 0x00F0) >> 4;
					
					m_reg[x] &= m_reg[y];
					incPC();
					break;

				case 3:
					// set rx to rx xor ry
					x = (m_opcode & 0x0F00) >> 8;
					y = (m_opcode & 0x00F0) >> 4;
					
					m_reg[x] ^= m_reg[y];
					incPC();
					break;

				case 4:
					// 8xy4
					// add vy to vx.
					// vf is set to 1 if overflow, 0 otherwise.
					x = (m_opcode & 0x0F00) >> 8;
					y = (m_opcode & 0x00F0) >> 4;
					m_reg[x] += m_reg[y];
					if (m_reg[x] > 0xFF)
					{
						m_reg[15] = 1;
					}

					else {
						m_reg[15] = 0;
					}
					incPC();
					break;

				case 5:
					// 8xy4
					// subtract vy from vx.
					// vf is set to 0 if underflow, 1 otherwise.
					x = (m_opcode & 0x0F00) >> 8;
					y = (m_opcode & 0x00F0) >> 4;
					m_reg[x] -= m_reg[y];
					if (m_reg[y] > m_reg[x])
					{
						m_reg[15] = 0;
					}
					else 
					{
						m_reg[15] = 1;
					}
					incPC();
					break;

				case 6:
					//store lsb in vx to vf. Then shift vx right.
					x = (m_opcode & 0x0F00) >> 8;
					lsb = m_reg[x] & 0x01;
					m_reg[15] = lsb;
					m_reg[x] >>= 1;
					incPC();
					break;

				case 7:
					// vx = vy - vx
					x = (m_opcode & 0x0F00) >> 8;
					y = (m_opcode & 0x00F0) >> 4;
					m_reg[x] = m_reg[y] - m_reg[x];
					if (m_reg[x] > m_reg[y])
					{
						//underflow
						m_reg[15] = 0;
					}
					else
					{
						m_reg[15] = 1;
					}
					incPC();
					break;

				case 0xE:
					x = (m_opcode & 0x0F00) >> 8;
					mask = 1 << 7;
					msb = m_reg[x] & mask;
					m_reg[15] = msb;
					m_reg[x] <<= 1;
					incPC();
					break;

				default:
					std::cout << "wrong opcode in branch 0x8 " << m_opcode << std::endl;
					exit(2);
					break;

			}
			break;
			
			case 0x9:
				// skip next ins if vx != vy
				x = (m_opcode & 0x0F00) >> 8;
				y = (m_opcode & 0x00F0) >> 4;
				if (m_reg[x] != m_reg[y])
				{
					incPC();
				}
				incPC();
				break;

			case 0xA:
				//Annn
				// set index to nnn
				m_index = m_opcode & 0x0FFF;
				incPC();
				break;

			case 0xB:
				// jump to address nnn + v0.
				m_pc = m_reg[0] + m_opcode & 0x0FFF;
				break;

			case 0xC:
				// cxnn
				// Vx = rand() & nn
				nn8 = m_opcode & 0x00FF;
				regIndex = (m_opcode & 0x0F00) >> 8;
				m_reg[regIndex] = m_randVal(m_randGen) & nn8;
				incPC();
				break;

			case 0xD:
				//dxyn
				// draw sprite at coordinate vx, vy
				// width 8 (mem width), height n
				// sprite is coded as bits starting at memory location Index.
				// if any pixel is flipped from set to unset, vf = 1. Otherwise vf = 0.

				xx = (m_opcode & 0x0F00) >> 8;
				yy = (m_opcode & 0x00F0) >> 4;
				//m_reg[15] = 0;
				
				xPos = m_reg[xx];
				yPos = m_reg[yy];
				height = m_opcode & 0x000F;
				m_reg[15] = 0;

				for (int y = 0; y < height; y++)
				{
					uint8_t pixelLine = m_mem[m_index + y]; // line of the sprite to be drawn
					for (int x = 0; x < 8; x++)
					{
						msb = 0x80;
						// check whether a bit in the line is on or off
						//start with 1000 0000. Each time move 1 right by one and repeat the comparison.
						uint8_t pixel = pixelLine & (msb >> x);
						bool screenPixel = m_video[(yPos + y) * 64 + (xPos + x)];

						// if drawing to a spot that already contains a pixel, set vf flag on.
						if (pixel != 0)
						{
							if (screenPixel)
							{
								m_reg[15] = 1;
							}
							
							m_video[((yPos + y) % 32) * 64 + ((xPos + x) % 64)] ^= 1;
						}
						// if pixel is 1, draw it.
						
						
					}
				}
				m_drawFlag = true;
				incPC();
				break;

			case 0xE:
				x = (m_opcode & 0x0F00) >> 8;
				nn16 = m_opcode & 0x00FF;

				if (nn16 == 0x9E)
					// skip next ins if key is pressed
				{
					if (m_keypad[m_reg[x]] != 0)
					{
						incPC();
					}
				}

				else if (nn16 == 0xA1)
					// skip if key is not pressed
				{
					if (m_keypad[m_reg[x]] == 0)
					{
						incPC();
					}
				}

				else
				{
					std::cout << "unknown opcode in branch 0xE " << m_opcode;
					exit(2);
				}

				incPC();
				break;

			case 0xF:
				x = (m_opcode & 0x0F00) >> 8;
				uint8_t ins = m_opcode & 0x00FF;

				switch (ins)
				{
					case 0x07:
						// set vx to the value of delay timer
						m_reg[x] = m_delayTimer;
						incPC();
						break;

					case 0x0A:
						// await key press
						
						keyPressed = false;
						for (uint8_t i = 0; i < 16; i++)
						{
							if (m_keypad[i] != 0)
							{
								m_reg[x] = i;
								keyPressed = true;
								
							}
						}
						if (!keyPressed)
						{
							return;
						}

						incPC();
						break;

					case 0x15:
						m_delayTimer = m_reg[x];
						incPC();
						break;

					case 0x18:
						m_soundTimer = m_reg[x];
						incPC();
						break;

					case 0x1E:
						m_index += m_reg[x];
						incPC();
						break;

					case 0x29:
						// store into  index the start of a desired digit.
						// the row has been stored into a register previously.
						// Each digit is 5 bytes, so that is used as an offset.
						m_index = FONTSET_ADDRESS + m_reg[x] * 5;
						incPC();
						break;

					case 0x33:
						m_mem[m_index] = m_reg[x] / 100;
						m_mem[m_index + 1] = (m_reg[x] / 10) % 10;
						m_mem[m_index + 2] = m_reg[x] % 10;
						incPC();
						break;

					case 0x55:
						// dump registers into memory starting at address Index.
						for (uint8_t i = 0; i<=x; i++)
						{
							m_mem[m_index + i] = m_reg[i];
							
						}
						incPC();
						break;

					case 0x65:
						// Fill registers from memory starting at address Index.
						for (uint8_t i = 0; i <= x; i++)
						{
							m_reg[i] = m_mem[m_index + i];
						
						}
						
						incPC();
						break;

					default:
						break;
				}

			
					


	}

	m_delayTimer--;
	m_soundTimer--;
}

bool* Chip8::getGraphics()
{
	return m_video;
}
