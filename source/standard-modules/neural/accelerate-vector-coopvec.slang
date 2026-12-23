implementing neural;

/// Gradient address for one CoopVec layer.
/// Carries the linear gradient pointer (used for bias gradients and row-major
/// weight gradients after layout conversion) together with the layer's separate
/// TrainingOptimal weight-gradient buffer.
/// GradT selects the accumulation precision: half (Float16) or float (Float32).
public struct CoopVecLayerGradientAddress<GradT = half> : IPointerLikeAddress<half>
    where GradT : __BuiltinFloatingPointType
{
    public typealias Differential = CoopVecLayerGradientAddress<GradT>;
    typealias BufferType = GradT*;

    private GradT* ptr;
    internal void* weightGradient;

    public __init(GradT* linear, void* weightGradient = nullptr)
    {
        static_assert(
            GradT is half || GradT is float,
            "CoopVecLayerGradientAddress only supports half or float gradient accumulation");
        this.ptr = linear;
        this.weightGradient = weightGradient;
    }

    public __init(void* weightGradient)
    {
        static_assert(
            GradT is half || GradT is float,
            "CoopVecLayerGradientAddress only supports half or float gradient accumulation");
        this.ptr = nullptr;
        this.weightGradient = weightGradient;
    }

    public __subscript(uint index) -> half
    {
        [nonmutating] get { return __realCast<half>(ptr[index]); }
        [mutating] set { ptr[index] = __realCast<GradT>(newValue); }
    }

    [ForwardDerivative(getOffsetFwd)]
    public This getOffset(int elements)
    {
        // FFLayer uses this offset for bias gradients. The opaque weight buffer belongs to the layer.
        return no_diff(This(ptr + elements, weightGradient));
    }

    static DifferentialPtrPair<This> getOffsetFwd(
        DifferentialPtrPair<This> address, int elements)
    {
        return DifferentialPtrPair<This>(
            address.p.getOffset(elements), address.d.getOffset(elements));
    }

    internal GradT* getBuffer() { return ptr; }
    internal uint getBaseIndex() { return 0; }

    public void atomicAdd(uint index, half value)
    {
        if (GradT is half)
            PointerAddress<half>(reinterpret<half*>(ptr)).atomicAdd(index, value);
        else
            PointerAddress<float>(reinterpret<float*>(ptr)).atomicAdd(index, float(value));
    }

    public void atomicAdd(uint index, half2 value)
    {
        if (GradT is half)
            PointerAddress<half>(reinterpret<half*>(ptr)).atomicAdd(index, value);
        else
            PointerAddress<float>(reinterpret<float*>(ptr)).atomicAdd(index, float2(value));
    }

    internal uint4 readUint4<DstType, bool IsAligned, uint ActualBoundary>(int offsetIndex)
        where DstType : __BuiltinFloatingPointType
        where DstType.Differential == DstType
    {
        if (GradT is half)
            return PointerAddress<half>(reinterpret<half*>(ptr))
                .readUint4<DstType, IsAligned, ActualBoundary>(offsetIndex);
        return PointerAddress<float>(reinterpret<float*>(ptr))
            .readUint4<DstType, IsAligned, ActualBoundary>(offsetIndex);
    }

    internal void writeUint4Atomic<SrcType, bool IsAligned, uint ActualBoundary>(
        int offsetIndex, uint4 value)
        where SrcType : __BuiltinFloatingPointType
        where SrcType.Differential == SrcType
    {
        if (GradT is half)
            PointerAddress<half>(reinterpret<half*>(ptr))
                .writeUint4Atomic<SrcType, IsAligned, ActualBoundary>(offsetIndex, value);
        else
            PointerAddress<float>(reinterpret<float*>(ptr))
                .writeUint4Atomic<SrcType, IsAligned, ActualBoundary>(offsetIndex, value);
    }
}

/// Addresses one FP16 CoopVec layer's row-major parameters.
/// GradT selects the gradient accumulation precision for reverse-mode differentiation:
/// half (Float16 accumulation) or float (Float32 accumulation).
/// Allocate and clear each layer's TrainingOptimal weight-gradient buffer with the matching
/// component type, then convert it to row-major after dispatch before reading weight gradients.
public struct CoopVecLayerAddress<GradT = half> : IPointerLikeAddress<half>
    where GradT : __BuiltinFloatingPointType
{
    public typealias Differential = CoopVecLayerGradientAddress<GradT>;
    typealias BufferType = half*;

    no_diff private PointerAddress<half> linear;

    public __init(half* linear)
    {
        static_assert(
            GradT is half || GradT is float,
            "CoopVecLayerAddress only supports half or float gradient accumulation");
        this.linear = PointerAddress<half>(linear);
    }

    public __subscript(uint index) -> half
    {
        [nonmutating] get { return linear[index]; }
        [mutating] set { linear[index] = newValue; }
    }

    [ForwardDerivative(getOffsetFwd)]
    public This getOffset(int elements)
    {
        return no_diff(This(linear.getBuffer() + elements));
    }

    static DifferentialPtrPair<This> getOffsetFwd(
        DifferentialPtrPair<This> address, int elements)
    {
        return DifferentialPtrPair<This>(
            address.p.getOffset(elements), address.d.getOffset(elements));
    }

    internal half* getBuffer() { return linear.getBuffer(); }
    internal uint getBaseIndex() { return 0; }

    public void atomicAdd(uint index, half value) { linear.atomicAdd(index, value); }
    public void atomicAdd(uint index, half2 value) { linear.atomicAdd(index, value); }

    internal uint4 readUint4<DstType, bool IsAligned, uint ActualBoundary>(int offsetIndex)
        where DstType : __BuiltinFloatingPointType
        where DstType.Differential == DstType
    {
        return linear.readUint4<DstType, IsAligned, ActualBoundary>(offsetIndex);
    }

    internal void writeUint4Atomic<SrcType, bool IsAligned, uint ActualBoundary>(
        int offsetIndex, uint4 value)
        where SrcType : __BuiltinFloatingPointType
        where SrcType.Differential == SrcType
    {
        linear.writeUint4Atomic<SrcType, IsAligned, ActualBoundary>(offsetIndex, value);
    }
}

/// Native FP16 cooperative vector for Vulkan/SPIR-V. Use it with LinearLayout and
/// CoopVecLayerAddress<GradT> (GradT = half or float). Weight and weight-gradient pointers
/// must be 64-byte aligned, bias and bias-gradient pointers must be 16-byte aligned, and
/// the weight row stride must be a multiple of 16 bytes. Construct a separate address for
/// each layer. Supports forward evaluation and reverse-mode differentiation with FP16 or
/// FP32 gradient accumulation.
[require(spirv, cooperative_vector)]
public struct CoopVecVector<int N> : IVector<half>
{
    public typealias Differential = CoopVecVector<N>;
    public static const int Size = N;
    private static const uint WeightStride = N * sizeof(half);
    private static const CoopVecComponentType Component = CoopVecComponentType.Float16;

    private CoopVec<half, N> data;

    public int getCount() { return N; }

    public __init() { this.data = CoopVec<half, N>(half(0)); }
    public __init(half value) { this.data = CoopVec<half, N>(value); }
    public __init(half[N] values)
    {
        [ForceUnroll]
        for (int i = 0; i < N; ++i)
            this.data[i] = values[i];
    }
    public __init(This other) { this.data = other.data; }
    private __init(CoopVec<half, N> data) { this.data = data; }

    public __init<InputArray : IArray<half>>(InputArray values)
    {
        static_assert(values.getCount() >= N, "The size of the input array must match the vector size");
        [ForceUnroll]
        for (int i = 0; i < N; ++i)
            this.data[i] = values[i];
    }

    public __subscript(int index) -> half
    {
        [Differentiable] get { return data[index]; }
        [Differentiable] set { data[index] = newValue; }
    }

    override internal uint4 readUint4(int uint4Index)
    {
        half[8] values;
        [ForceUnroll]
        for (int i = 0; i < 8; ++i)
        {
            int index = uint4Index * 8 + i;
            values[i] = index < N ? data[index] : half(0);
        }
        return bit_cast<uint4>(values);
    }

    private static half* parameterPointer<Address, Layout>(Address address)
        where Address : IPointerLikeAddress<half>
        where Layout : IStorageLayout
    {
        static_assert(
            Address is CoopVecLayerAddress<half> || Address is CoopVecLayerAddress<float>,
            "CoopVecVector requires CoopVecLayerAddress<half> or CoopVecLayerAddress<float>");
        static_assert(Layout is LinearLayout, "CoopVecVector requires LinearLayout");
        static_assert(WeightStride % 16 == 0, "CoopVecVector requires a 16-byte weight row stride");
        if (Address is CoopVecLayerAddress<half>)
            return reinterpret<CoopVecLayerAddress<half>>(address).getBuffer();
        return reinterpret<CoopVecLayerAddress<float>>(address).getBuffer();
    }

    [require(spirv, cooperative_vector_training)]
    private static void accumulateWeightGradient<GradAddress, Layout, let M : int>(
        GradAddress gradients,
        CoopVec<half, M> dy,
        CoopVec<half, N> x)
        where GradAddress : IPointerLikeAddress<half>
        where Layout : IStorageLayout
    {
        static_assert(
            GradAddress is CoopVecLayerGradientAddress<half> ||
                GradAddress is CoopVecLayerGradientAddress<float>,
            "CoopVecVector backward requires CoopVecLayerGradientAddress<half> or CoopVecLayerGradientAddress<float>");
        static_assert(Layout is LinearLayout, "CoopVecVector requires LinearLayout");
        if (GradAddress is CoopVecLayerGradientAddress<half>)
        {
            let g = reinterpret<CoopVecLayerGradientAddress<half>>(gradients);
            coopVecOuterProductAccumulate(
                dy, x, g.weightGradient, 0,
                CoopVecMatrixLayout.TrainingOptimal, CoopVecComponentType.Float16);
        }
        else
        {
            let g = reinterpret<CoopVecLayerGradientAddress<float>>(gradients);
            coopVecOuterProductAccumulate(
                dy, x, g.weightGradient, 0,
                CoopVecMatrixLayout.TrainingOptimal, CoopVecComponentType.Float32);
        }
    }

    [require(spirv, cooperative_vector_training)]
    private static void accumulateBiasGradient<GradAddress, Layout, let M : int>(
        GradAddress biasGradient,
        CoopVec<half, M> dy)
        where GradAddress : IPointerLikeAddress<half>
        where Layout : IStorageLayout
    {
        static_assert(
            GradAddress is CoopVecLayerGradientAddress<half> ||
                GradAddress is CoopVecLayerGradientAddress<float>,
            "CoopVecVector backward requires CoopVecLayerGradientAddress<half> or CoopVecLayerGradientAddress<float>");
        static_assert(Layout is LinearLayout, "CoopVecVector requires LinearLayout");
        if (GradAddress is CoopVecLayerGradientAddress<half>)
        {
            let g = reinterpret<CoopVecLayerGradientAddress<half>>(biasGradient);
            coopVecReduceSumAccumulate(dy, (void*)g.getBuffer());
        }
        else
        {
            let g = reinterpret<CoopVecLayerGradientAddress<float>>(biasGradient);
            let dyFloat = CoopVec<float, M>(dy);
            coopVecReduceSumAccumulate(dyFloat, (void*)g.getBuffer());
        }
    }

    static OutputVector makeOutput<OutputVector>(CoopVec<half, OutputVector.Size> v)
        where OutputVector : IVector<half>
    {
        OutputVector result = OutputVector();
        [ForceUnroll]
        for (int i = 0; i < OutputVector.Size; ++i)
            result[i] = v[i];
        return result;
    }

    private static CoopVec<half, OutputVector.Size> readOutputGradient<OutputVector>(
        OutputVector.Differential dOutput)
        where OutputVector : IVector<half>
        where OutputVector.Differential : IVector<half>
    {
        CoopVec<half, OutputVector.Size> dy;
        [ForceUnroll]
        for (int i = 0; i < OutputVector.Size; ++i)
            dy[i] = dOutput[i];
        return dy;
    }

    [HasTrivialForwardDerivative]
    [BackwardDerivative(linearTransformBwd)]
    public OutputVector linearTransform<Address, Layout, OutputVector>(Address weights)
        where Address : IPointerLikeAddress<half>
        where Address.Differential : IPointerLikeAddress<half>
        where Layout : IStorageLayout
        where OutputVector : IVector<half>
    {
        let matrix = parameterPointer<Address, Layout>(weights);
        let result = coopVecMatMul<half, OutputVector.Size>(
            data, Component, (void*)matrix, Component,
            CoopVecMatrixLayout.RowMajor, false, WeightStride);
        return makeOutput<OutputVector>(result);
    }

    [HasTrivialForwardDerivative]
    [BackwardDerivative(linearTransformBwd)]
    public OutputVector linearTransform<Address, Layout, OutputVector>(Address weights, Address bias)
        where Address : IPointerLikeAddress<half>
        where Address.Differential : IPointerLikeAddress<half>
        where Layout : IStorageLayout
        where OutputVector : IVector<half>
    {
        let matrix = parameterPointer<Address, Layout>(weights);
        let biasValues = parameterPointer<Address, Layout>(bias);
        let result = coopVecMatMulAdd<half, OutputVector.Size>(
            data, Component, (void*)matrix, Component,
            (void*)biasValues, Component,
            CoopVecMatrixLayout.RowMajor, false, WeightStride);
        return makeOutput<OutputVector>(result);
    }

    [require(spirv, cooperative_vector_training)]
    private static void backward<Layout, Address, OutputVector>(
        inout DifferentialPair<This> input,
        DifferentialPtrPair<Address> weights,
        CoopVec<half, OutputVector.Size> dy)
        where Layout : IStorageLayout
        where Address : IPointerLikeAddress<half>
        where Address.Differential : IPointerLikeAddress<half>
        where OutputVector : IVector<half>
    {
        let matrix = parameterPointer<Address, Layout>(weights.p);
        accumulateWeightGradient<Address.Differential, Layout, OutputVector.Size>(
            weights.d, dy, input.p.data);

        // Viewing the row-major matrix as column-major applies its transpose.
        let dx = coopVecMatMul<half, N>(
            dy, Component, (void*)matrix, Component,
            CoopVecMatrixLayout.ColumnMajor, false, WeightStride);
        input = diffPair(input.p, This(dx));
    }

    [require(spirv, cooperative_vector_training)]
    static void linearTransformBwd<Address, Layout, OutputVector>(
        inout DifferentialPair<This> input,
        DifferentialPtrPair<Address> weights,
        OutputVector.Differential dOutput)
        where Address : IPointerLikeAddress<half>
        where Address.Differential : IPointerLikeAddress<half>
        where Layout : IStorageLayout
        where OutputVector : IVector<half>
        where OutputVector.Differential : IVector<half>
    {
        backward<Layout, Address, OutputVector>(input, weights, readOutputGradient<OutputVector>(dOutput));
    }

    [require(spirv, cooperative_vector_training)]
    static void linearTransformBwd<Address, Layout, OutputVector>(
        inout DifferentialPair<This> input,
        DifferentialPtrPair<Address> weights,
        DifferentialPtrPair<Address> bias,
        OutputVector.Differential dOutput)
        where Address : IPointerLikeAddress<half>
        where Address.Differential : IPointerLikeAddress<half>
        where Layout : IStorageLayout
        where OutputVector : IVector<half>
        where OutputVector.Differential : IVector<half>
    {
        let dy = readOutputGradient<OutputVector>(dOutput);
        backward<Layout, Address, OutputVector>(input, weights, dy);
        accumulateBiasGradient<Address.Differential, Layout, OutputVector.Size>(bias.d, dy);
    }
}
