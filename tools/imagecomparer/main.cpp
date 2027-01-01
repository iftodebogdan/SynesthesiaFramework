#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

#include <SDL3/SDL.h>

#pragma warning(push, 0)
#include <FLIP.h>
#pragma warning(pop)

static constexpr int BLOCK_SIZE = 32;

struct Image
{
    int Width = 0;
    int Height = 0;
    std::vector<float> Colors; // linear RGB
};

static bool Load(const char* const path, Image& image)
{
    SDL_Surface* const file = SDL_LoadPNG(path);
    SDL_Surface* const surface = file ? SDL_ConvertSurface(file, SDL_PIXELFORMAT_RGB24) : nullptr;
    SDL_DestroySurface(file);
    if (!surface)
    {
        fprintf(stderr, "%s could not be loaded: %s\n", path, SDL_GetError());
        return false;
    }

    image.Width = surface->w;
    image.Height = surface->h;
    for (int y = 0; y < surface->h; y++)
    {
        const Uint8* const row = (const Uint8*)surface->pixels + y * surface->pitch;
        for (int i = 0; i < surface->w * 3; i++)
            image.Colors.push_back(FLIP::color3::sRGBToLinearRGB(row[i] / 255.f));
    }

    SDL_DestroySurface(surface);
    return true;
}

// The brighter a pixel, the more it differs
static bool SaveMap(const char* const path, const float* const differences, const int multiplier, const int width, const int height)
{
    std::vector<Uint8> pixels;
    for (int i = 0; i < width * height; i++)
    {
        const FLIP::color3& color = FLIP::MapMagma[(int)(std::min(differences[i] * multiplier, 1.f) * 255.f + 0.5f)];
        for (const float channel : { color.x, color.y, color.z })
            pixels.push_back((Uint8)(channel * 255.f + 0.5f));
    }

    SDL_Surface* const surface = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_RGB24, pixels.data(), width * 3);
    const bool isSaved = surface && SDL_SavePNG(surface, path);
    if (!isSaved)
        fprintf(stderr, "%s could not be saved: %s\n", path, SDL_GetError());
    SDL_DestroySurface(surface);
    return isSaved;
}

int main(const int argc, const char* const* const argv)
{
    if (argc != 5)
    {
        fprintf(stderr,
            "ImageComparer <reference.png> <rendered.png> <limit> <map.png>\n\n"
            "Tells how different a rendered image and its reference look: 0 is the same, and 1 is as different as black and white.\n"
            "That is FLIP's average in the block of %d x %d pixels that differs the most. If it is above\n"
            "the limit, the exit code is 1, and the map shows where they differ. The second line of the output then tells by how much\n"
            "the differences in the map are multiplied, to make small ones visible.\n", BLOCK_SIZE, BLOCK_SIZE);
        return 2;
    }

    Image reference, rendered;
    if (!Load(argv[1], reference) || !Load(argv[2], rendered))
        return 2;

    const int width = reference.Width, height = reference.Height;
    if (rendered.Width != width || rendered.Height != height)
    {
        printf("%d x %d pixels instead of %d x %d\n", rendered.Width, rendered.Height, width, height);
        return 1;
    }

    float mean = 0.f;
    float* differencesRaw = nullptr;
    FLIP::Parameters parameters;
    FLIP::evaluate(reference.Colors.data(), rendered.Colors.data(), width, height, false, parameters, false, false, mean, &differencesRaw);
    const std::unique_ptr<float[]> differences(differencesRaw);

    // The average of the whole image would hide a mistake in a small part of it
    float worst = 0.f;
    int worstX = 0, worstY = 0;
    for (int blockY = 0; blockY < height; blockY += BLOCK_SIZE)
    {
        for (int blockX = 0; blockX < width; blockX += BLOCK_SIZE)
        {
            const int endX = std::min(blockX + BLOCK_SIZE, width), endY = std::min(blockY + BLOCK_SIZE, height);
            float sum = 0.f;
            for (int y = blockY; y < endY; y++)
                for (int x = blockX; x < endX; x++)
                    sum += differences[y * width + x];

            const float average = sum / ((endX - blockX) * (endY - blockY));
            if (average > worst)
            {
                worst = average;
                worstX = blockX;
                worstY = blockY;
            }
        }
    }

    const float limit = (float)atof(argv[3]);
    printf("%.3f (limit %.3f) at %d, %d\n", worst, limit, worstX, worstY);
    if (worst <= limit)
        return 0;

    // The worst block gets a medium brightness. The brightest pixel would be a bad measure, because it is often a single one.
    const int multiplier = std::max(1, (int)(0.5f / worst + 0.5f));
    printf("%d\n", multiplier);
    return SaveMap(argv[4], differences.get(), multiplier, width, height) ? 1 : 2;
}
