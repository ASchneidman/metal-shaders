#define NS_PRIVATE_IMPLEMENTATION
#define MTL_PRIVATE_IMPLEMENTATION

#include <iostream>
#include <fstream>
#include <sstream>
#include <Foundation/Foundation.hpp>
#include <Metal/Metal.hpp>

static const int N = 1024;

int main() {
    // --- Device & command queue ---
    MTL::Device *device = MTL::CreateSystemDefaultDevice();
    if (!device) {
        std::cerr << "Metal is not supported on this machine.\n";
        return 1;
    }
    std::cout << "Device: " << device->name()->utf8String() << "\n";

    MTL::CommandQueue *queue = device->newCommandQueue();

    // --- Load shader source at runtime ---
    NS::Error *error = nullptr;
    std::ifstream shaderFile("shaders/add.metal");
    if (!shaderFile.is_open()) {
        std::cerr << "Failed to open shaders/add.metal\n";
        return 1;
    }
    std::ostringstream ss;
    ss << shaderFile.rdbuf();
    std::string shaderSource = ss.str();
    NS::String *source = NS::String::string(shaderSource.c_str(), NS::UTF8StringEncoding);

    MTL::CompileOptions *opts = MTL::CompileOptions::alloc()->init();
    MTL::Library *library = device->newLibrary(source, opts, &error);
    opts->release();
    if (!library) {
        std::cerr << "Shader compile error: " << error->description()->utf8String() << "\n";
        return 1;
    }

    MTL::Function *addFn = library->newFunction(NS::String::string("add_arrays", NS::UTF8StringEncoding));
    MTL::ComputePipelineState *pipeline = device->newComputePipelineState(addFn, &error);
    if (!pipeline) {
        std::cerr << "Pipeline error: " << error->description()->utf8String() << "\n";
        return 1;
    }

    // --- Create buffers ---
    size_t bufferSize = N * sizeof(float);
    MTL::Buffer *bufA = device->newBuffer(bufferSize, MTL::ResourceStorageModeShared);
    MTL::Buffer *bufB = device->newBuffer(bufferSize, MTL::ResourceStorageModeShared);
    MTL::Buffer *bufC = device->newBuffer(bufferSize, MTL::ResourceStorageModeShared);

    float *a = static_cast<float *>(bufA->contents());
    float *b = static_cast<float *>(bufB->contents());
    for (int i = 0; i < N; i++) {
        a[i] = static_cast<float>(i);
        b[i] = static_cast<float>(i * 2);
    }

    // --- Encode & dispatch ---
    MTL::CommandBuffer *cmdBuf = queue->commandBuffer();
    MTL::ComputeCommandEncoder *encoder = cmdBuf->computeCommandEncoder();

    encoder->setComputePipelineState(pipeline);
    encoder->setBuffer(bufA, 0, 0);
    encoder->setBuffer(bufB, 0, 1);
    encoder->setBuffer(bufC, 0, 2);

    NS::UInteger threadGroupSize = std::min((NS::UInteger)pipeline->maxTotalThreadsPerThreadgroup(), (NS::UInteger)N);
    encoder->dispatchThreads(MTL::Size(N, 1, 1), MTL::Size(threadGroupSize, 1, 1));
    encoder->endEncoding();

    cmdBuf->commit();
    cmdBuf->waitUntilCompleted();

    // --- Read back results ---
    float *c = static_cast<float *>(bufC->contents());
    std::cout << "First 10 results of C = A + B:\n";
    for (int i = 0; i < 10; i++) {
        std::cout << "  C[" << i << "] = " << c[i]
                  << "  (" << a[i] << " + " << b[i] << ")\n";
    }

    int errors = 0;
    for (int i = 0; i < N; i++) {
        if (c[i] != a[i] + b[i]) errors++;
    }
    std::cout << (N - errors) << "/" << N << " correct.\n";

    // --- Cleanup ---
    bufC->release();
    bufB->release();
    bufA->release();
    pipeline->release();
    addFn->release();
    library->release();
    queue->release();
    device->release();

    return 0;
}
