#include "RsOpprf_Tests.h"
#include "volePSI/RsOprf.h"
#include "volePSI/RsOpprf.h"
#include "cryptoTools/Network/Channel.h"
#include "cryptoTools/Network/Session.h"
#include "cryptoTools/Network/IOService.h"
#include <iomanip>
#include "Common.h"

using namespace volePSI;
using namespace oc;


void RsOpprf_eval_blk_test(const CLP&)
{
    RsOpprfSender sender;
    RsOpprfReceiver recver;


    auto sockets = cp::LocalAsyncSocket::makePair();


    u64 n = 4000;
    PRNG prng0(block(0, 0));
    PRNG prng1(block(0, 1));

    std::vector<block> vals(n), out(n), recvOut(n);

    prng0.get(vals.data(), n);
    prng0.get(out.data(), n);

    auto p0 = sender.send(n, vals, out, prng0, 1, sockets[0]);
    auto p1 = recver.receive(n, vals, recvOut, prng1, 1, sockets[1]);

    eval(p0, p1);

    u64 count = 0;
    for (u64 i = 0; i < n; ++i)
    {
        auto v = sender.eval<block>(vals[i]);
        if (recvOut[i] != v || recvOut[i] != out[i])
        {
            if (count < 10)
                std::cout << i << " recv= " << recvOut[i] << ", send = " << v << ", send* = " << out[i] << std::endl;
            else
                break;

            ++count;
        }
    }
    if (count)
        throw RTE_LOC;
}

template<typename Vec>
std::string hex(const Vec& v)
{
    auto d = (u8*)v.data();
    auto s = v.size() * sizeof(typename Vec::value_type);
    std::stringstream ss;
    for (u64 i = 0; i < s; ++i)
        ss << std::hex << std::setw(2) << std::setfill('0') << (int)d[i];
    return ss.str();
}

void RsOpprf_eval_blk_mtx_test(const CLP&)
{
    RsOpprfSender sender;
    RsOpprfReceiver recver;

    auto sockets = cp::LocalAsyncSocket::makePair();


    u64 n = 4000;
    u64 m = 7;
    PRNG prng0(block(0, 0));
    PRNG prng1(block(0, 1));

    std::vector<block> vals(n);
    oc::Matrix<block> out(n, m), out2(n, m), recvOut(n, m);

    prng0.get(vals.data(), n);
    prng0.get(out.data(), n);


    auto p0 = sender.send(n, vals, out, prng0, 1, sockets[0]);
    auto p1 = recver.receive(n, vals, recvOut, prng1, 1, sockets[1]);

    eval(p0, p1);
    
    sender.eval(vals, out2, 1);

    u64 count = 0;
    for (u64 i = 0; i < n; ++i)
    {
        auto c0 = memcmp(recvOut[i].data(), out[i].data(), m * sizeof(block)) != 0;
        auto c1 = memcmp(recvOut[i].data(), out2[i].data(), m * sizeof(block)) != 0;
        if (c0 || c1)
        {
            if (count < 10)
                std::cout << i << "\n\t " << hex(recvOut[i]) << "\n\t " << hex(out2[i]) << "\n\t " << hex(out[i]) << std::endl;
            else
                break;

            ++count;
        }
    }
    if (count)
        throw RTE_LOC;
}

void RsOpprf_eval_u8_test(const CLP&)
{
    RsOpprfSender sender;
    RsOpprfReceiver recver;

    auto sockets = cp::LocalAsyncSocket::makePair();

    u64 n = 4000;
    PRNG prng0(block(0, 0));
    PRNG prng1(block(0, 1));

    std::vector<block> vals(n);
    std::vector<u8> out(n), recvOut(n);

    prng0.get(vals.data(), n);
    prng0.get(out.data(), n);

    auto p0 = sender.send<u8>(n, vals, out, prng0, 1, sockets[0]);
    auto p1 = recver.receive<u8>(n, vals, recvOut, prng1, 1, sockets[1]);

    eval(p0, p1);
    
    u64 count = 0;
    for (u64 i = 0; i < n; ++i)
    {
        auto v = sender.eval<u8>(vals[i]);
        if (recvOut[i] != v || recvOut[i] != out[i])
        {
            if (count < 10)
                std::cout << i << " " << recvOut[i] << " " << v << " " << out[i] << std::endl;
            else
                break;

            ++count;
        }
    }
    if (count)
        throw RTE_LOC;
}



void RsOpprf_eval_u8_mtx_test(const CLP&)
{
    // Cover every end-alignment residue, the reported 4015-by-17 case,
    // and widths on both sides of the direct block and expansion paths.
    for (u64 n : {1, 2, 15, 240, 241, 242, 243, 244, 245, 246, 247,
                  248, 249, 250, 251, 252, 253, 254, 255, 4015})
    for (u64 m : {7, 16, 17, 18, 23, 31, 32, 33})
    {
        RsOpprfSender sender;
        RsOpprfReceiver recver;

        auto sockets = cp::LocalAsyncSocket::makePair();

        PRNG prng0(block(0, 0));
        PRNG prng1(block(0, 1));

        std::vector<block> vals(n);
        oc::Matrix<u8> out(n, m), out2(n, m), recvOut(n, m);

        prng0.get(vals.data(), n);
        prng0.get(out.data(), out.size());

        auto p0 = sender.send(n, vals, out, prng0, 1, sockets[0]);
        auto p1 = recver.receive(n, vals, recvOut, prng1, 1, sockets[1]);

        eval(p0, p1);
    

        sender.eval(vals, out2, 1);

        u64 count = 0;
        for (u64 i = 0; i < n; ++i)
        {
            auto c0 = memcmp(recvOut[i].data(), out[i].data(), m * sizeof(u8)) != 0;
            auto c1 = memcmp(recvOut[i].data(), out2[i].data(), m * sizeof(u8)) != 0;
            if (c0 || c1)
            {
                if (count < 10)
                    std::cout << "n=" << n << " m=" << m << " row=" << i << " "
                        << hex(recvOut[i]) << " " << hex(out2[i]) << " " << hex(out[i]) << std::endl;
                else
                    break;

                ++count;
            }
        }
        if (count)
            throw RTE_LOC;
    }
}
