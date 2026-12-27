
#include <SFML/Graphics.hpp>
#include <cstdint>
#include <fstream>
#include <random>
#include <chrono>
#include <iostream>
#include <cstring>//for memset ig

#include <optional>

const unsigned int START_ADDRESS = 0x200;
const unsigned int FONT_SET_SIZE = 80;
const unsigned int FONTSET_START_ADDRESS = 0x50;

const unsigned int VIDEO_WIDTH = 64;
const unsigned int VIDEO_HEIGHT = 32;




uint8_t fontset[FONT_SET_SIZE] =
{
	0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
	0x20, 0x60, 0x20, 0x20, 0x70, // 1
	0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
	0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
	0x90, 0x90, 0xF0, 0x10, 0x10, // 4
	0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
	0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
	0xF0, 0x10, 0x20, 0x40, 0x40, // 7
	0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
	0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
	0xF0, 0x90, 0xF0, 0x90, 0x90, // A
	0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
	0xF0, 0x80, 0x80, 0x80, 0xF0, // C
	0xE0, 0x90, 0x90, 0x90, 0xE0, // D
	0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
	0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};



class Chip8
{
public:
	uint8_t registers[16]{};
	uint8_t memory[4096]{};
	uint16_t index{};
	uint16_t pc{};
	uint16_t stack[16]{};
	uint8_t sp{};
	uint8_t delayTimer{};
	uint8_t soundTimer{};
	uint8_t keypad[16]{};
	uint32_t video[64 * 32]{};
	uint16_t opcode;

	
	std::default_random_engine randGen;
	std::uniform_int_distribution<uint8_t> randByte;



	typedef void (Chip8::*Chip8Func)(); // just a alias we made
	//a pointer to a function inside Chip8 that takes no arguments and returns void

	Chip8Func table[0xF + 1];
	Chip8Func table0[0xE + 1];
	Chip8Func table8[0xE + 1];
	Chip8Func tableE[0xE + 1];
	Chip8Func tableF[0x65 + 1];

	//no idea what is this?call a function , which is mmeber of another function??
	Chip8() : randGen(std::chrono::system_clock::now().time_since_epoch().count())
	{
		
		pc = START_ADDRESS;

		for (unsigned int i = 0; i < FONT_SET_SIZE; ++i){
			memory[FONTSET_START_ADDRESS + i] = fontset[i];
		}

		//yay a random generator for 0 to 255
		//it just maps the random number neatly from 0 to 255, as the name suggests
		randByte = std::uniform_int_distribution<uint8_t>(0, 255U);


		table[0x0] = &Chip8::Table0;

		table[0x1] = &Chip8::OP_1nnn;
		table[0x2] = &Chip8::OP_2nnn;
		table[0x3] = &Chip8::OP_3xkk;
		table[0x4] = &Chip8::OP_4xkk;
		table[0x5] = &Chip8::OP_5xy0;
		table[0x6] = &Chip8::OP_6xkk;
		table[0x7] = &Chip8::OP_7xkk;

		table[0x8] = &Chip8::Table8;

		table[0x9] = &Chip8::OP_9xy0;
		table[0xA] = &Chip8::OP_Annn;
		table[0xB] = &Chip8::OP_Bnnn;
		table[0xC] = &Chip8::OP_Cxkk;
		table[0xD] = &Chip8::OP_Dxyn;

		table[0xE] = &Chip8::TableE;
		table[0xF] = &Chip8::TableF;

		for (size_t i = 0; i <= 0xE; i++)
		{
			table0[i] = &Chip8::OP_NULL;
			table8[i] = &Chip8::OP_NULL;
			tableE[i] = &Chip8::OP_NULL;
			// it is first setting it empty then later fills it
		}

		table0[0x0] = &Chip8::OP_00E0;
		table0[0xE] = &Chip8::OP_00EE;

		table8[0x0] = &Chip8::OP_8xy0;
		table8[0x1] = &Chip8::OP_8xy1;
		table8[0x2] = &Chip8::OP_8xy2;
		table8[0x3] = &Chip8::OP_8xy3;
		table8[0x4] = &Chip8::OP_8xy4;
		table8[0x5] = &Chip8::OP_8xy5;
		table8[0x6] = &Chip8::OP_8xy6;
		table8[0x7] = &Chip8::OP_8xy7;
		table8[0xE] = &Chip8::OP_8xyE;

		tableE[0x1] = &Chip8::OP_ExA1;
		tableE[0xE] = &Chip8::OP_Ex9E;

		for (size_t i = 0; i <= 0x65; i++)
		{
			tableF[i] = &Chip8::OP_NULL;
		}

		tableF[0x07] = &Chip8::OP_Fx07;
		tableF[0x0A] = &Chip8::OP_Fx0A;
		tableF[0x15] = &Chip8::OP_Fx15;
		tableF[0x18] = &Chip8::OP_Fx18;
		tableF[0x1E] = &Chip8::OP_Fx1E;
		tableF[0x29] = &Chip8::OP_Fx29;
		tableF[0x33] = &Chip8::OP_Fx33;
		tableF[0x55] = &Chip8::OP_Fx55;
		tableF[0x65] = &Chip8::OP_Fx65;

		//essentially we just populated the array tables with the respective functions, took some time to digest it
		
	}

	void LoadROM(char const* filename)
	{
		
		std::ifstream file(filename, std::ios::binary | std::ios::ate);

		if (file.is_open())
		{
			
			std::streampos size = file.tellg();
			char* buffer = new char[size];

			
			file.seekg(0, std::ios::beg);
			file.read(buffer, size);
			file.close();

			
			for (long i = 0; i < size; ++i)
			{memory[START_ADDRESS + i] = buffer[i];}
			

			
			delete[] buffer;
		}
	}



	//tables:
	void Table0() { ((*this).*(table0[opcode & 0x000Fu]))(); }
	void Table8() { ((*this).*(table8[opcode & 0x000Fu]))(); }
	void TableE() { ((*this).*(tableE[opcode & 0x000Fu]))(); }
	void TableF() { ((*this).*(tableF[opcode & 0x00FFu]))(); }
	void OP_NULL() {}





	//instructions, 34 of them, oh god it will take time :(


	//1 [clears the screen nothing special]
	void OP_00E0(){
		std::memset(video,0,sizeof(video));
	}


	//2 RET , stack me jo bhi gaya tha uspe store hua tha yk fir vapis return krte vkt aa gya , like 0x202 pe aa gya vapis and --sp cuz currently empty pe hoga
	void OP_00EE(){
		--sp;
		pc = stack[sp];
	}

	//3 learnt new: 1 is fixed here nnn represents any 3 hex xode like a parameter shall i say
	// it is jump method or command
	void OP_1nnn(){

		pc = opcode & 0x0FFFu; //opcode contains an extra 1 in front yk so erase that with bitwise &
		//ok so 'u' tells compiler it is unsigned
	
	}


	//4 call a function
	void OP_2nnn(){

		uint16_t address = opcode & 0xFFFu;

		stack[sp] = pc;
		sp++;
		pc = address;                                                
	}

	//5 if is equal to some register, skip the command
	void OP_3xkk(){

		uint8_t Vx = (opcode & 0x0F00u) >> 8u; // one hex bit is 4 bit wide ok/ toh shift krke we get it at last like 0x200 to 0x002 :)
		uint8_t byte = opcode & 0x0FFu; //bitmask to get the byte, upar bas register nikaala

		if(registers[Vx]==byte){
			pc+=2;
		}
	}

	//6 same as 5 just , !=
	void OP_4xkk(){

		uint8_t Vx = (opcode & 0x0F00u) >> 8u; // one hex bit is 4 bit wide ok/ toh shift krke we get it at last like 0x200 to 0x002 :)
		uint8_t byte = opcode & 0x0FFu; //bitmask to get the byte, upar bas register nikaala

		if(registers[Vx]!=byte){
			pc+=2;
		}
	}

	//7 compare 2 registers and skip if equal , why not code it myself without looking??

	void OP_5xy0(){

		uint8_t Vx =(opcode & 0x0F00u) >> 8u;
		uint8_t Vy =(opcode & 0x00F0u) >> 4u;

		if(registers[Vx]==registers[Vy]){ //couldnt we just do vx == vy? eh idk
			pc+=2;
		}

	}

	//8 set a regiser to a byte
	void OP_6xkk(){

		uint8_t Vx =(opcode & 0x0F00u) >> 8u;
		uint8_t byte = opcode & 0x00FFu;

		registers[Vx] = byte;

	}

	//9 adder
	void OP_7xkk(){
		uint8_t Vx =(opcode & 0x0F00u) >> 8u;
		uint8_t byte = opcode & 0x00FFu;

		registers[Vx]+=byte;

	}


	//10 sets registers equal 
	//at this point i can implement many of them without any help, better i guess?
	void OP_8xy0(){
		uint8_t Vx =(opcode & 0x0F00u) >> 8u;
		uint8_t Vy =(opcode & 0x00F0u) >> 4u;

		registers[Vx] = Vy[registers];  //Oooo im so quirky *(Vy + registers)

	}

	//11 hmm, set vx to vx or vy , but how would itbe used? anyways its a standard operation, we take many things granted
	void OP_8xy1(){
		uint8_t Vx =(opcode & 0x0F00u) >> 8u;
		uint8_t Vy =(opcode & 0x00F0u) >> 4u;
		
		registers[Vx] = registers[Vx] | registers[Vy];


	}

	//12 same with anddddd
	void OP_8xy2(){
		uint8_t Vx =(opcode & 0x0F00u) >> 8u;
		uint8_t Vy =(opcode & 0x00F0u) >> 4u;
		
		registers[Vx] = registers[Vx] & registers[Vy];

	}


	//13same with xor
	void OP_8xy3(){
		uint8_t Vx =(opcode & 0x0F00u) >> 8u;
		uint8_t Vy =(opcode & 0x00F0u) >> 4u;
		
		registers[Vx] = registers[Vx] ^ registers[Vy];

	}

	//14 hmm interesting addition , using Vf for first time, making it for overflow, niceeeeeee
	void OP_8xy4(){
		uint8_t Vx =(opcode & 0x0F00u) >> 8u;
		uint8_t Vy =(opcode & 0x00F0u) >> 4u;


		uint16_t sum = registers[Vx]+registers[Vy];


		if (sum > 255U){
			registers[0xF] = 1;
		}
		else
		{
			registers[0xF] = 0;
		}

		registers[Vx] = sum & 0x00FFu;

	}


	//15subtraction, didnt understand the desciption on first time
	void OP_8xy5(){

		uint8_t Vx =(opcode & 0x0F00u) >> 8u;
		uint8_t Vy =(opcode & 0x00F0u) >> 4u;

		//hmm here  Vf is no borrow flag ok, agar vx < vy toh ham usko 0 rkh de rhe Vf ko hmm
			if (registers[Vx] > registers[Vy]){
				registers[0xF] = 1;
			}
			else{
				registers[0xF] = 0;
			}

			registers[Vx] -= registers[Vy];

		//pehle compare kara cuz vx changes so have to select the flag before

	}


	//16 operation for dividing by 2 basically
	void OP_8xy6(){


		uint8_t Vx = (opcode & 0x0F00) >> 8u;


		registers[0xF] = registers[Vx] & 0x1;

		registers[Vx]>>=1; //bit shifted once to right, so divided by 2 and stored thre remainder in Vf
	}


	//17 opposite subtraction for vy - vx
	void OP_8xy7(){
		uint8_t Vx =(opcode & 0x0F00u) >> 8u;
		uint8_t Vy =(opcode & 0x00F0u) >> 4u;

			if (registers[Vy] > registers[Vx]){
				registers[0xF] = 1;
			}
			else
			{
				registers[0xF] = 0;
			}

			registers[Vx] = registers[Vy] - registers[Vx];

			// turns out vx is always the destination target, got it

	}

	//18 8xyE SHL shift left

	void OP_8xyE(){
		uint8_t Vx =(opcode & 0x0F00u) >> 8u;
		//uint8_t Vy =(opcode & 0x00F0u) >> 4u; //many times it is not used,.... differnce between chip8 and superchip8, padha iske baare me very intereting, commands were changed later on but naming convension stayed same

		registers[0xF] = (registers[Vx] & 0x80u) >> 7u;

		registers[Vx] <<= 1;



	}



	//19 ended with 8*** finallyyy
	//just skip instrcton if register aint equal

	void OP_9xy0(){
		uint8_t Vx =(opcode & 0x0F00u) >> 8u;
		uint8_t Vy =(opcode & 0x00F0u) >> 4u;

		if(registers[Vx]!=registers[Vy]){

			pc+=2;//quick reminder: each instruction is made of 2 of them ok, so pc+=2
		}
	}


	//20 load address to I, hmm let me see first
	void OP_Annn(){

		uint16_t address = opcode & 0x0FFFu;

		index = address;
	}


	//21 jump pc to 0th register  along with address parameter , ehh where would it be used no idea but implementation wise bohot simple h
	void OP_Bnnn(){


		uint16_t address = opcode & 0x0FFFu;

		pc = registers[0] + address;
	}

	//22 cxkk = vx  = random and kk
	void OP_Cxkk(){

		uint8_t Vx = (opcode & 0x0F00u)>>8u;
		uint8_t byte = opcode & 0x00FFu;

		//hmm setit to random bitmasked with byte

		registers[Vx] = randByte(randGen) & byte ;

		//hmm so bitmaskign lets us generate random number WITH some constraint like some bits should be 0

	}

	//23 Dxyn : draw method, yeah we cant yk use the screen ffffffff whatever it was uint32 yk cant xor it with a normal bit
	//so just use if condition and xor with ffffffff
	void OP_Dxyn(){


		uint8_t Vx = (opcode & 0x0F00u) >> 8u;
		uint8_t Vy = (opcode & 0x00F0u) >> 4u;


		uint8_t height  = (opcode & 0x000Fu);
		//c++ doesnt have uint4_t , got it

		uint8_t xPos = registers[Vx] % VIDEO_WIDTH;
		uint8_t yPos = registers[Vy] % VIDEO_HEIGHT;

		//flag to 9
		registers[0xF] = 0;

		for (unsigned int row = 0; row < height; ++row)
		{
		uint8_t spriteByte = memory[index + row];

		for (unsigned int col = 0; col < 8; ++col)
		{
			uint8_t spritePixel = spriteByte & (0x80u >> col);
			uint32_t* screenPixel = &video[(yPos + row) * VIDEO_WIDTH + (xPos + col)];

			
			if (spritePixel)
			{
				
				if (*screenPixel == 0xFFFFFFFF)
				{
					registers[0xF] = 1;
				}
				*screenPixel ^= 0xFFFFFFFF;
			}
		}

		}

	}


	//24 ex9e, skip if key pressed in vx

	void OP_Ex9E(){

		uint8_t Vx = (opcode & 0x0F00u)>>8u;

		uint8_t key= registers[Vx];

		if(keypad[key]){

			pc+=2;
		}


	}


	//25 exa1 pichle ka bilkul ulta
	void OP_ExA1(){

		uint8_t Vx = (opcode & 0x0F00u)>>8u;

		uint8_t key= registers[Vx];

		if(!keypad[key]){

			pc+=2;
		}


	}


	//26 delay the timer  , pretty easy
	void OP_Fx07(){

		uint8_t Vx = (opcode & 0x0F00u) >> 8u;
		registers[Vx] = delayTimer;
	}

	//27 wait till a key is ressed, hmm justdoing pc-= 2 does the job, ok

	void OP_Fx0A(){


		uint8_t Vx = (opcode & 0x0F00u) >> 8u;

		//very non-good code incoming:
		if (keypad[0]){
			registers[Vx] = 0;
		}
		else if (keypad[1])
		{
			registers[Vx] = 1;
		}
		else if (keypad[2])
		{
			registers[Vx] = 2;
		}
		else if (keypad[3])
		{
			registers[Vx] = 3;
		}
		else if (keypad[4])
		{
			registers[Vx] = 4;
		}
		else if (keypad[5])
		{
			registers[Vx] = 5;
		}
		else if (keypad[6])
		{
			registers[Vx] = 6;
		}
		else if (keypad[7])
		{
			registers[Vx] = 7;
		}
		else if (keypad[8])
		{
			registers[Vx] = 8;
		}
		else if (keypad[9])
		{
			registers[Vx] = 9;
		}
		else if (keypad[10])
		{
			registers[Vx] = 10;
		}
		else if (keypad[11])
		{
			registers[Vx] = 11;
		}
		else if (keypad[12])
		{
			registers[Vx] = 12;
		}
		else if (keypad[13])
		{
			registers[Vx] = 13;
		}
		else if (keypad[14])
		{
			registers[Vx] = 14;
		}
		else if (keypad[15])
		{
			registers[Vx] = 15;
		}
		else
		{
			pc -= 2;
		}

	}


	//28 Fx15 , wow put delay timer to vx
	void OP_Fx15(){
		uint8_t Vx = (opcode & 0x0F00u) >> 8u;

		delayTimer = registers[Vx];


	}

	//29 fx18 : set sound timer = vx, ig we are not using sound though, well see
	void OP_Fx18(){

		uint8_t Vx = (opcode & 0x0F00u) >> 8u;
		soundTimer = registers[Vx];

	}


	//30 fx1e, only 4 more left phewww  just i = i + vx

	void OP_Fx1E(){

		uint8_t Vx = (opcode & 0x0F00u) >> 8u;

		index += registers[Vx];
	}


	//31
	void OP_Fx29(){

		uint8_t Vx = (opcode & 0x0F00u) >> 8u;
		uint8_t digit = registers[Vx];

		index = FONTSET_START_ADDRESS + (5 * digit);
		//each characte ris 5 bytes^^^^^^^^^^^^^
	}

	//32 binary coded decimal
	// will have to read before coding this one seems a little complex tbh

	// ok so it is to split a number into norml decimal aaah makes sense
	void OP_Fx33(){
		uint8_t Vx = (opcode & 0x0F00u) >> 8u;
		uint8_t value = registers[Vx];

		// Ones-place
		memory[index + 2] = value % 10;
		value /= 10;

		// Tens-place
		memory[index + 1] = value % 10;
		value /= 10;

		// Hundreds-place
		memory[index] = value % 10;

		//makes very much sense!!
	}


	//33
	//load till vo to vx , at index as bookmark, index is very helpful i note
	void OP_Fx55(){
		uint8_t Vx = (opcode & 0x0F00u) >> 8u;
		for (uint8_t i = 0; i <= Vx; ++i){
			memory[index + i] = registers[i];
		}
	}


	//34 finally last one to code , same as last instead of storing, it reads
	void OP_Fx65(){
		uint8_t Vx = (opcode & 0x0F00u) >> 8u;
		for (uint8_t i = 0; i <= Vx; ++i){
			registers[i] = memory[index+i];
		}

	}




	// moving forward, will have to use function pointers........
	// fast forward: WHAT IS THIS SYNTAXXX

	//op_null is there taaki it just calls and soes nothing if something rom corrupts, and not just crash,....


	//learning pointer functions, should i just use a switch statement?... nah, i can do it


	//finally got a fist of it




	void Cycle(){
		// Fetch
		opcode = (memory[pc] << 8u) | memory[pc + 1];

		// increment the PC
		pc += 2;

		// Decode and Execute
		((*this).*(table[(opcode & 0xF000u) >> 12u]))(); //shifting by 12 , almost forgot to do it

		// Decrement the delay timer if it's been set
		if (delayTimer > 0)
		{
			--delayTimer;
		}

		// Decrement the sound timer if it's been set
		if (soundTimer > 0)
		{
			--soundTimer;
		}
	}
};











//sfml starts here
//have already used sfml in past eh pretty easy from here ig


int main(int argc, char** argv)
{
    if (argc != 3)
    {
        std::cerr << "Usage: " << argv[0] << " <Delay in ms> <ROM>\n";
        return 1;
    }

    float cycleDelay = std::stof(argv[1]);
    char const* romFilename = argv[2];

    const unsigned int windowWidth = 2400u;
    const unsigned int windowHeight = 1200u;
    const unsigned int videoWidth = 64u;
    const unsigned int videoHeight = 32u;

    // crreate window, 64x32 texture, and scaled sprite
    sf::RenderWindow window(
        sf::VideoMode({windowWidth, windowHeight}),
        "chip8-emu"
    );
    sf::Texture texture({videoWidth, videoHeight});
    sf::Sprite sprite(texture);
    sprite.setScale({
        static_cast<float>(windowWidth) / videoWidth,
        static_cast<float>(windowHeight) / videoHeight
    });

    // Set up CHIP-8 and load ROM
    Chip8 chip8;
    chip8.LoadROM(romFilename);

    auto lastCycleTime = std::chrono::high_resolution_clock::now();

    // Game loop
    while (window.isOpen())
    {
        //event handler yk
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
            else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                if (keyPressed->code == sf::Keyboard::Key::Escape)
                    window.close();

                switch (keyPressed->code)
                {
                    case sf::Keyboard::Key::X:    chip8.keypad[0x0] = 1; break;
                    case sf::Keyboard::Key::Num1: chip8.keypad[0x1] = 1; break;
                    case sf::Keyboard::Key::Num2: chip8.keypad[0x2] = 1; break;
                    case sf::Keyboard::Key::Num3: chip8.keypad[0x3] = 1; break;
                    case sf::Keyboard::Key::Q:    chip8.keypad[0x4] = 1; break;
                    case sf::Keyboard::Key::W:    chip8.keypad[0x5] = 1; break;
                    case sf::Keyboard::Key::E:    chip8.keypad[0x6] = 1; break;
                    case sf::Keyboard::Key::A:    chip8.keypad[0x7] = 1; break;
                    case sf::Keyboard::Key::S:    chip8.keypad[0x8] = 1; break;
                    case sf::Keyboard::Key::D:    chip8.keypad[0x9] = 1; break;
                    case sf::Keyboard::Key::Z:    chip8.keypad[0xA] = 1; break;
                    case sf::Keyboard::Key::C:    chip8.keypad[0xB] = 1; break;
                    case sf::Keyboard::Key::Num4: chip8.keypad[0xC] = 1; break;
                    case sf::Keyboard::Key::R:    chip8.keypad[0xD] = 1; break;
                    case sf::Keyboard::Key::F:    chip8.keypad[0xE] = 1; break;
                    case sf::Keyboard::Key::V:    chip8.keypad[0xF] = 1; break;
                    default: break;
                }
            }
            else if (const auto* keyReleased = event->getIf<sf::Event::KeyReleased>())
            {
                switch (keyReleased->code)
                {
                    case sf::Keyboard::Key::X:    chip8.keypad[0x0] = 0; break;
                    case sf::Keyboard::Key::Num1: chip8.keypad[0x1] = 0; break;
                    case sf::Keyboard::Key::Num2: chip8.keypad[0x2] = 0; break;
                    case sf::Keyboard::Key::Num3: chip8.keypad[0x3] = 0; break;
                    case sf::Keyboard::Key::Q:    chip8.keypad[0x4] = 0; break;
                    case sf::Keyboard::Key::W:    chip8.keypad[0x5] = 0; break;
                    case sf::Keyboard::Key::E:    chip8.keypad[0x6] = 0; break;
                    case sf::Keyboard::Key::A:    chip8.keypad[0x7] = 0; break;
                    case sf::Keyboard::Key::S:    chip8.keypad[0x8] = 0; break;
                    case sf::Keyboard::Key::D:    chip8.keypad[0x9] = 0; break;
                    case sf::Keyboard::Key::Z:    chip8.keypad[0xA] = 0; break;
                    case sf::Keyboard::Key::C:    chip8.keypad[0xB] = 0; break;
                    case sf::Keyboard::Key::Num4: chip8.keypad[0xC] = 0; break;
                    case sf::Keyboard::Key::R:    chip8.keypad[0xD] = 0; break;
                    case sf::Keyboard::Key::F:    chip8.keypad[0xE] = 0; break;
                    case sf::Keyboard::Key::V:    chip8.keypad[0xF] = 0; break;
                    default: break;
                }
            }
        }

       // cup= way too fast so slow down
        auto currentTime = std::chrono::high_resolution_clock::now();
        float dt = std::chrono::duration<float, std::chrono::milliseconds::period>(currentTime - lastCycleTime).count();

        if (dt > cycleDelay)
        {
            lastCycleTime = currentTime;

            chip8.Cycle();

            // just draw and finish it already took too much work
            texture.update(reinterpret_cast<std::uint8_t const*>(chip8.video));
            window.clear(sf::Color::Black);
            window.draw(sprite);
            window.display();
        }
    }

    return 0;
}
