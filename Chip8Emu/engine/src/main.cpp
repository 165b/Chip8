#include<SFML/Graphics.hpp>
#include<filesystem>
#include<iostream>
#include"../../chip8-emu/src/Chip8.hpp"


int main()
{
   constexpr int pixelW = 100;
   constexpr int pixelH = 100;
   constexpr int pixels_n = pixelW * pixelH * 4;

   sf::Vertex vertex;
   sf::VertexArray triangle(sf::PrimitiveType::Triangles, 3);

   // define the position of the triangle's points
   triangle[0].position = sf::Vector2f(10.f, 10.f);
   triangle[1].position = sf::Vector2f(100.f, 10.f);
   triangle[2].position = sf::Vector2f(100.f, 100.f);

   // define the color of the triangle's points
   triangle[0].color = sf::Color::Red;
   triangle[1].color = sf::Color::Blue;
   triangle[2].color = sf::Color::Green;

    // primitives consist of multiple vertexes, so an array is needed
   sf::VertexArray pixel(sf::PrimitiveType::Points,3);
   pixel[0].position = sf::Vector2f(10.f, 10.f);
   pixel[1].position = sf::Vector2f(100.f, 10.f);
   pixel[2].position = sf::Vector2f(100.f, 100.f);

   // define the color of the triangle's points
   pixel[0].color = sf::Color::Red;
   pixel[1].color = sf::Color::Blue;
   pixel[2].color = sf::Color::Green;

   //int pixels[pixels_n];
   // sf::Texture tex(sf::Vector2u({pixelW, pixelH}));
   //sf::Sprite sprite(tex);
    
   sf::Keyboard::Scancode keys[] =
   {
       sf::Keyboard::Scancode::Num1,
       sf::Keyboard::Scancode::Num2,
       sf::Keyboard::Scancode::Num3,
       sf::Keyboard::Scancode::Num4,
       sf::Keyboard::Scancode::Q,
       sf::Keyboard::Scancode::W,
       sf::Keyboard::Scancode::E,
       sf::Keyboard::Scancode::R,
       sf::Keyboard::Scancode::A,
       sf::Keyboard::Scancode::S,
       sf::Keyboard::Scancode::D,
       sf::Keyboard::Scancode::F,
       sf::Keyboard::Scancode::Z,
       sf::Keyboard::Scancode::X,
       sf::Keyboard::Scancode::C,
       sf::Keyboard::Scancode::V
   };

    Chip8 chip8;
    chip8.loadROM("./game/pong");
    sf::RenderWindow window(sf::VideoMode({ 640, 480 }), "Pixel-8");
    window.setFramerateLimit(60);
  
    float col;
    // scale pixels in relation to window size
    float scale = window.getSize().x / pixelW;

    //sprite.setScale({ scale, scale });
    //tex.update(pixels);
   
    sf::RectangleShape screen[64*32];

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();

            if (const sf::Event::KeyPressed* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                 
                for (int i = 0; i < 16; i++)
                {
                    if (keyPressed->scancode == keys[i])
                        //sf::Keyboard::Key k = keyPressed->code;
                        chip8.setKeyPad(i, 1);
                }
            }

            if (const sf::Event::KeyReleased* keyReleased = event->getIf<sf::Event::KeyReleased>())
            {
             for (int i = 0; i < 16; i++)
                {
                    if (keyReleased->scancode == keys[i])
                        //sf::Keyboard::Key k = keyPressed->code;
                        chip8.setKeyPad(i, 0);
                }
              
            }
        }
        chip8.emulateCycle();

        if (chip8.m_drawFlag)
        {
            bool* gfx = chip8.getGraphics();

            for (uint32_t i = 0; i < 64 * 32; i++)
            {
                float y = i / 64;
                int x = i % 64;
                col = float(x);
                //x = float(x);
                if (gfx[i])
                {
                    sf::RectangleShape rect(sf::Vector2f({ 10,10 }));
                    rect.setFillColor(sf::Color::Green);

                    rect.setPosition({ col * 10,y * 10 });
                    screen[i] = rect;

                }
            }
            window.clear();

            for (auto& pixel : screen)
            {
                window.draw(pixel);
            }
            window.display();

            for (auto& pixel : screen)
            {
                pixel.setFillColor(sf::Color::Black);
                //@fix, should empty the container.
            }
            chip8.m_drawFlag = false;
        }

        pixel[0].color = sf::Color::Red;
        pixel[0].texCoords = sf::Vector2f({ 50,50 });
       
    }
	return 0;
}