/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2009-2013 Steven G. Kargl
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice unmodified, this list of conditions, and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Optimized by Bruce D. Evans.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/ld128/s_expl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as ld128/expl.c: the code for the long double of arm64 (binary128,
 * whose leading bit is implicit), built for that architecture only, the code
 * for the other format being in libpok/libm/ld80/expl.c; the code of
 * lib/msun/ld128/k_expl.h (main, 2813ca7d2514) is in it: __k_expl(), a static
 * inline function of that header, is a function of this file, declared in
 * math_private.h for sinhl(), coshl() and tanhl(), with the constants and the
 * table of the header, which expl() and expm1l() use too (the file was
 * ld128/k_expl.c, which had only them); __k_hexpl() and __hexpl(), the other
 * functions of the header, are in libpok/libm/k_hexpl.c, and __ldexp_cexpl(),
 * for <complex.h>, which libpok doesn't have, is left out; INTERVALS and
 * LOG2_INTERVALS are KEXPL_INTERVALS and KEXPL_LOG2_INTERVALS of math_private.h
 * and the type of the table is ldbl_expl_tbl_t of libpok/libm/<arch>/_fpmath.h;
 * rnint() of math_private.h is written out with DBL_RNINT_SHIFT of
 * math_private.h (the sum is a double, as there); irint() is a cast to int, as
 * on all architectures but i386; SUM2P() of math_private.h, a sum of its two
 * arguments evaluated in their own types, is written out as that sum; ENTERI(),
 * RETURNI() and RETURNF(), which do nothing on x86_64 and arm64 but return, are
 * left out (a plain return) and so is <ieeefp.h>, for i386; BIAS is
 * LDBL_EXP_BIAS of math_private.h; the union is the typedef ieee_l2bits_t of
 * libpok/libm/fpmath.h; the pairs of the table, written without their braces,
 * have them (-Wmissing-braces), each on two lines (80 columns), and the comment
 * of the table's type is before the table; the comment of expl() on scalbnl()
 * for sparc64 is left out; the comments of __k_expl() and of the header are in
 * the Doxygen headers; the comments in hex of the constants that went past 80
 * columns are on a line of their own above them, and so are the comments after
 * a line of code that went past 80 columns (inside the block that the line
 * opens); the alias of the binary128 name (__weak_reference), which libpok
 * doesn't have, is left out; the file and the functions have Doxygen headers,
 * with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces; if and else
 * instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * expl() and expm1l() of libm for the long double of arm64,
 * with their kernel @p{__k_expl()} (FreeBSD msun).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const double
/*
 * ln2/INTERVALS = L1+L2 (hi+lo decomposition for multiplication).  L1 must
 * have at least 22 (= log2(|LDBL_MIN_EXP-extras|) + log2(INTERVALS)) lowest
 * bits zero so that multiplication of it by n is exact.
 */
INV_L = 1.8466496523378731e+2,		/*  0x171547652b82fe.0p-45 */
L2 = -1.0253670638894731e-29;		/* -0x1.9ff0342542fc3p-97 */
static const long double
/* 0x1.62e42fefa39ef35793c768000000p-8 */
L1 = 5.41521234812457272982212595914567508e-3L;

/*
 * XXX values in hex in comments have been lost (or were never present)
 * from here.
 */
static const long double
/*
 * Domain [-0.002708, 0.002708], range ~[-2.4021e-38, 2.4234e-38]:
 * |exp(x) - p(x)| < 2**-124.9
 * (0.002708 is ln2/(2*INTERVALS) rounded up a little).
 *
 * XXX the coeffs aren't very carefully rounded, and I get 3.6 more bits.
 */
A2 = 0.5,
A3 = 1.66666666666666666666666666651085500e-1L,
A4 = 4.16666666666666666666666666425885320e-2L,
A5 = 8.33333333333333333334522877160175842e-3L,
A6 = 1.38888888888888888889971139751596836e-3L;

static const double
A7 = 1.9841269841269470e-4,		/*  0x1.a01a01a019f91p-13 */
A8 = 2.4801587301585286e-5,		/*  0x1.71de3ec75a967p-19 */
A9 = 2.7557324277411235e-6,		/*  0x1.71de3ec75a967p-19 */
A10 = 2.7557333722375069e-7;		/*  0x1.27e505ab56259p-22 */

/*
 * hi must be rounded to at most 106 bits so that multiplication
 * by r1 in expm1l() is exact, but it is rounded to 88 bits due to
 * historical accidents.
 *
 * XXX it is wasteful to use long double for both hi and lo.  ld128
 * exp2l() uses only float for lo (in a very differently organized
 * table; ld80 exp2l() is different again.  It uses 2 doubles in a
 * table organized like this one.  1 double and 1 float would
 * suffice).  There are different packing/locality/alignment/caching
 * problems with these methods.
 *
 * XXX C's bad %a format makes the bits unreadable.  They happen
 * to all line up for the hi values 1 before the point and 88
 * in 22 nybbles, but for the low values the nybbles are shifted
 * randomly.
 */
static const ldbl_expl_tbl_t tbl[KEXPL_INTERVALS] = {
	{ 0x1p0L,
	  0x0p0L },
	{ 0x1.0163da9fb33356d84a66aep0L,
	  0x3.36dcdfa4003ec04c360be2404078p-92L },
	{ 0x1.02c9a3e778060ee6f7cacap0L,
	  0x4.f7a29bde93d70a2cabc5cb89ba10p-92L },
	{ 0x1.04315e86e7f84bd738f9a2p0L,
	  0xd.a47e6ed040bb4bfc05af6455e9b8p-96L },
	{ 0x1.059b0d31585743ae7c548ep0L,
	  0xb.68ca417fe53e3495f7df4baf84a0p-92L },
	{ 0x1.0706b29ddf6ddc6dc403a8p0L,
	  0x1.d87b27ed07cb8b092ac75e311753p-88L },
	{ 0x1.0874518759bc808c35f25cp0L,
	  0x1.9427fa2b041b2d6829d8993a0d01p-88L },
	{ 0x1.09e3ecac6f3834521e060cp0L,
	  0x5.84d6b74ba2e023da730e7fccb758p-92L },
	{ 0x1.0b5586cf9890f6298b92b6p0L,
	  0x1.1842a98364291408b3ceb0a2a2bbp-88L },
	{ 0x1.0cc922b7247f7407b705b8p0L,
	  0x9.3dc5e8aac564e6fe2ef1d431fd98p-92L },
	{ 0x1.0e3ec32d3d1a2020742e4ep0L,
	  0x1.8af6a552ac4b358b1129e9f966a4p-88L },
	{ 0x1.0fb66affed31af232091dcp0L,
	  0x1.8a1426514e0b627bda694a400a27p-88L },
	{ 0x1.11301d0125b50a4ebbf1aep0L,
	  0xd.9318ceac5cc47ab166ee57427178p-92L },
	{ 0x1.12abdc06c31cbfb92bad32p0L,
	  0x4.d68e2f7270bdf7cedf94eb1cb818p-92L },
	{ 0x1.1429aaea92ddfb34101942p0L,
	  0x1.b2586d01844b389bea7aedd221d4p-88L },
	{ 0x1.15a98c8a58e512480d573cp0L,
	  0x1.d5613bf92a2b618ee31b376c2689p-88L },
	{ 0x1.172b83c7d517adcdf7c8c4p0L,
	  0x1.0eb14a792035509ff7d758693f24p-88L },
	{ 0x1.18af9388c8de9bbbf70b9ap0L,
	  0x3.c2505c97c0102e5f1211941d2840p-92L },
	{ 0x1.1a35beb6fcb753cb698f68p0L,
	  0x1.2d1c835a6c30724d5cfae31b84e5p-88L },
	{ 0x1.1bbe084045cd39ab1e72b4p0L,
	  0x4.27e35f9acb57e473915519a1b448p-92L },
	{ 0x1.1d4873168b9aa7805b8028p0L,
	  0x9.90f07a98b42206e46166cf051d70p-92L },
	{ 0x1.1ed5022fcd91cb8819ff60p0L,
	  0x1.121d1e504d36c47474c9b7de6067p-88L },
	{ 0x1.2063b88628cd63b8eeb028p0L,
	  0x1.50929d0fc487d21c2b84004264dep-88L },
	{ 0x1.21f49917ddc962552fd292p0L,
	  0x9.4bdb4b61ea62477caa1dce823ba0p-92L },
	{ 0x1.2387a6e75623866c1fadb0p0L,
	  0x1.c15cb593b0328566902df69e4de2p-88L },
	{ 0x1.251ce4fb2a63f3582ab7dep0L,
	  0x9.e94811a9c8afdcf796934bc652d0p-92L },
	{ 0x1.26b4565e27cdd257a67328p0L,
	  0x1.d3b249dce4e9186ddd5ff44e6b08p-92L },
	{ 0x1.284dfe1f5638096cf15cf0p0L,
	  0x3.ca0967fdaa2e52d7c8106f2e262cp-92L },
	{ 0x1.29e9df51fdee12c25d15f4p0L,
	  0x1.a24aa3bca890ac08d203fed80a07p-88L },
	{ 0x1.2b87fd0dad98ffddea4652p0L,
	  0x1.8fcab88442fdc3cb6de4519165edp-88L },
	{ 0x1.2d285a6e4030b40091d536p0L,
	  0xd.075384589c1cd1b3e4018a6b1348p-92L },
	{ 0x1.2ecafa93e2f5611ca0f45cp0L,
	  0x1.523833af611bdcda253c554cf278p-88L },
	{ 0x1.306fe0a31b7152de8d5a46p0L,
	  0x3.05c85edecbc27343629f502f1af2p-92L },
	{ 0x1.32170fc4cd8313539cf1c2p0L,
	  0x1.008f86dde3220ae17a005b6412bep-88L },
	{ 0x1.33c08b26416ff4c9c8610cp0L,
	  0x1.96696bf95d1593039539d94d662bp-88L },
	{ 0x1.356c55f929ff0c94623476p0L,
	  0x3.73af38d6d8d6f9506c9bbc93cbc0p-92L },
	{ 0x1.371a7373aa9caa7145502ep0L,
	  0x1.4547987e3e12516bf9c699be432fp-88L },
	{ 0x1.38cae6d05d86585a9cb0d8p0L,
	  0x1.bed0c853bd30a02790931eb2e8f0p-88L },
	{ 0x1.3a7db34e59ff6ea1bc9298p0L,
	  0x1.e0a1d336163fe2f852ceeb134067p-88L },
	{ 0x1.3c32dc313a8e484001f228p0L,
	  0xb.58f3775e06ab66353001fae9fca0p-92L },
	{ 0x1.3dea64c12342235b41223ep0L,
	  0x1.3d773fba2cb82b8244267c54443fp-92L },
	{ 0x1.3fa4504ac801ba0bf701aap0L,
	  0x4.1832fb8c1c8dbdff2c49909e6c60p-92L },
	{ 0x1.4160a21f72e29f84325b8ep0L,
	  0x1.3db61fb352f0540e6ba05634413ep-88L },
	{ 0x1.431f5d950a896dc7044394p0L,
	  0x1.0ccec81e24b0caff7581ef4127f7p-92L },
	{ 0x1.44e086061892d03136f408p0L,
	  0x1.df019fbd4f3b48709b78591d5cb5p-88L },
	{ 0x1.46a41ed1d005772512f458p0L,
	  0x1.229d97df404ff21f39c1b594d3a8p-88L },
	{ 0x1.486a2b5c13cd013c1a3b68p0L,
	  0x1.062f03c3dd75ce8757f780e6ec99p-88L },
	{ 0x1.4a32af0d7d3de672d8bcf4p0L,
	  0x6.f9586461db1d878b1d148bd3ccb8p-92L },
	{ 0x1.4bfdad5362a271d4397afep0L,
	  0xc.42e20e0363ba2e159c579f82e4b0p-92L },
	{ 0x1.4dcb299fddd0d63b36ef1ap0L,
	  0x9.e0cc484b25a5566d0bd5f58ad238p-92L },
	{ 0x1.4f9b2769d2ca6ad33d8b68p0L,
	  0x1.aa073ee55e028497a329a7333dbap-88L },
	{ 0x1.516daa2cf6641c112f52c8p0L,
	  0x4.d822190e718226177d7608d20038p-92L },
	{ 0x1.5342b569d4f81df0a83c48p0L,
	  0x1.d86a63f4e672a3e429805b049465p-88L },
	{ 0x1.551a4ca5d920ec52ec6202p0L,
	  0x4.34ca672645dc6c124d6619a87574p-92L },
	{ 0x1.56f4736b527da66ecb0046p0L,
	  0x1.64eb3c00f2f5ab3d801d7cc7272dp-88L },
	{ 0x1.58d12d497c7fd252bc2b72p0L,
	  0x1.43bcf2ec936a970d9cc266f0072fp-88L },
	{ 0x1.5ab07dd48542958c930150p0L,
	  0x1.91eb345d88d7c81280e069fbdb63p-88L },
	{ 0x1.5c9268a5946b701c4b1b80p0L,
	  0x1.6986a203d84e6a4a92f179e71889p-88L },
	{ 0x1.5e76f15ad21486e9be4c20p0L,
	  0x3.99766a06548a05829e853bdb2b52p-92L },
	{ 0x1.605e1b976dc08b076f592ap0L,
	  0x4.86e3b34ead1b4769df867b9c89ccp-92L },
	{ 0x1.6247eb03a5584b1f0fa06ep0L,
	  0x1.d2da42bb1ceaf9f732275b8aef30p-88L },
	{ 0x1.6434634ccc31fc76f8714cp0L,
	  0x4.ed9a4e41000307103a18cf7a6e08p-92L },
	{ 0x1.66238825522249127d9e28p0L,
	  0x1.b8f314a337f4dc0a3adf1787ff74p-88L },
	{ 0x1.68155d44ca973081c57226p0L,
	  0x1.b9f32706bfe4e627d809a85dcc66p-88L },
	{ 0x1.6a09e667f3bcc908b2fb12p0L,
	  0x1.66ea957d3e3adec17512775099dap-88L },
	{ 0x1.6c012750bdabeed76a9980p0L,
	  0xf.4f33fdeb8b0ecd831106f57b3d00p-96L },
	{ 0x1.6dfb23c651a2ef220e2cbep0L,
	  0x1.bbaa834b3f11577ceefbe6c1c411p-92L },
	{ 0x1.6ff7df9519483cf87e1b4ep0L,
	  0x1.3e213bff9b702d5aa477c12523cep-88L },
	{ 0x1.71f75e8ec5f73dd2370f2ep0L,
	  0xf.0acd6cb434b562d9e8a20adda648p-92L },
	{ 0x1.73f9a48a58173bd5c9a4e6p0L,
	  0x8.ab1182ae217f3a7681759553e840p-92L },
	{ 0x1.75feb564267c8bf6e9aa32p0L,
	  0x1.a48b27071805e61a17b954a2dad8p-88L },
	{ 0x1.780694fde5d3f619ae0280p0L,
	  0x8.58b2bb2bdcf86cd08e35fb04c0f0p-92L },
	{ 0x1.7a11473eb0186d7d51023ep0L,
	  0x1.6cda1f5ef42b66977960531e821bp-88L },
	{ 0x1.7c1ed0130c1327c4933444p0L,
	  0x1.937562b2dc933d44fc828efd4c9cp-88L },
	{ 0x1.7e2f336cf4e62105d02ba0p0L,
	  0x1.5797e170a1427f8fcdf5f3906108p-88L },
	{ 0x1.80427543e1a11b60de6764p0L,
	  0x9.a354ea706b8e4d8b718a672bf7c8p-92L },
	{ 0x1.82589994cce128acf88afap0L,
	  0xb.34a010f6ad65cbbac0f532d39be0p-92L },
	{ 0x1.8471a4623c7acce52f6b96p0L,
	  0x1.c64095370f51f48817914dd78665p-88L },
	{ 0x1.868d99b4492ec80e41d90ap0L,
	  0xc.251707484d73f136fb5779656b70p-92L },
	{ 0x1.88ac7d98a669966530bcdep0L,
	  0x1.2d4e9d61283ef385de170ab20f96p-88L },
	{ 0x1.8ace5422aa0db5ba7c55a0p0L,
	  0x1.92c9bb3e6ed61f2733304a346d8fp-88L },
	{ 0x1.8cf3216b5448bef2aa1cd0p0L,
	  0x1.61c55d84a9848f8c453b3ca8c946p-88L },
	{ 0x1.8f1ae991577362b982745cp0L,
	  0x7.2ed804efc9b4ae1458ae946099d4p-92L },
	{ 0x1.9145b0b91ffc588a61b468p0L,
	  0x1.f6b70e01c2a90229a4c4309ea719p-88L },
	{ 0x1.93737b0cdc5e4f4501c3f2p0L,
	  0x5.40a22d2fc4af581b63e8326efe9cp-92L },
	{ 0x1.95a44cbc8520ee9b483694p0L,
	  0x1.a0fc6f7c7d61b2b3a22a0eab2cadp-88L },
	{ 0x1.97d829fde4e4f8b9e920f8p0L,
	  0x1.1e8bd7edb9d7144b6f6818084cc7p-88L },
	{ 0x1.9a0f170ca07b9ba3109b8cp0L,
	  0x4.6737beb19e1eada6825d3c557428p-92L },
	{ 0x1.9c49182a3f0901c7c46b06p0L,
	  0x1.1f2be58ddade50c217186c90b457p-88L },
	{ 0x1.9e86319e323231824ca78ep0L,
	  0x6.4c6e010f92c082bbadfaf605cfd4p-92L },
	{ 0x1.a0c667b5de564b29ada8b8p0L,
	  0xc.ab349aa0422a8da7d4512edac548p-92L },
	{ 0x1.a309bec4a2d3358c171f76p0L,
	  0x1.0daad547fa22c26d168ea762d854p-88L },
	{ 0x1.a5503b23e255c8b424491cp0L,
	  0xa.f87bc8050a405381703ef7caff50p-92L },
	{ 0x1.a799e1330b3586f2dfb2b0p0L,
	  0x1.58f1a98796ce8908ae852236ca94p-88L },
	{ 0x1.a9e6b5579fdbf43eb243bcp0L,
	  0x1.ff4c4c58b571cf465caf07b4b9f5p-88L },
	{ 0x1.ac36bbfd3f379c0db966a2p0L,
	  0x1.1265fc73e480712d20f8597a8e7bp-88L },
	{ 0x1.ae89f995ad3ad5e8734d16p0L,
	  0x1.73205a7fbc3ae675ea440b162d6cp-88L },
	{ 0x1.b0e07298db66590842acdep0L,
	  0x1.c6f6ca0e5dcae2aafffa7a0554cbp-88L },
	{ 0x1.b33a2b84f15faf6bfd0e7ap0L,
	  0x1.d947c2575781dbb49b1237c87b6ep-88L },
	{ 0x1.b59728de559398e3881110p0L,
	  0x1.64873c7171fefc410416be0a6525p-88L },
	{ 0x1.b7f76f2fb5e46eaa7b081ap0L,
	  0xb.53c5354c8903c356e4b625aacc28p-92L },
	{ 0x1.ba5b030a10649840cb3c6ap0L,
	  0xf.5b47f297203757e1cc6eadc8bad0p-92L },
	{ 0x1.bcc1e904bc1d2247ba0f44p0L,
	  0x1.b3d08cd0b20287092bd59be4ad98p-88L },
	{ 0x1.bf2c25bd71e088408d7024p0L,
	  0x1.18e3449fa073b356766dfb568ff4p-88L },
	{ 0x1.c199bdd85529c2220cb12ap0L,
	  0x9.1ba6679444964a36661240043970p-96L },
	{ 0x1.c40ab5fffd07a6d14df820p0L,
	  0xf.1828a5366fd387a7bdd54cdf7300p-92L },
	{ 0x1.c67f12e57d14b4a2137fd2p0L,
	  0xf.2b301dd9e6b151a6d1f9d5d5f520p-96L },
	{ 0x1.c8f6d9406e7b511acbc488p0L,
	  0x5.c442ddb55820171f319d9e5076a8p-96L },
	{ 0x1.cb720dcef90691503cbd1ep0L,
	  0x9.49db761d9559ac0cb6dd3ed599e0p-92L },
	{ 0x1.cdf0b555dc3f9c44f8958ep0L,
	  0x1.ac51be515f8c58bdfb6f5740a3a4p-88L },
	{ 0x1.d072d4a07897b8d0f22f20p0L,
	  0x1.a158e18fbbfc625f09f4cca40874p-88L },
	{ 0x1.d2f87080d89f18ade12398p0L,
	  0x9.ea2025b4c56553f5cdee4c924728p-92L },
	{ 0x1.d5818dcfba48725da05aeap0L,
	  0x1.66e0dca9f589f559c0876ff23830p-88L },
	{ 0x1.d80e316c98397bb84f9d04p0L,
	  0x8.805f84bec614de269900ddf98d28p-92L },
	{ 0x1.da9e603db3285708c01a5ap0L,
	  0x1.6d4c97f6246f0ec614ec95c99392p-88L },
	{ 0x1.dd321f301b4604b695de3cp0L,
	  0x6.30a393215299e30d4fb73503c348p-96L },
	{ 0x1.dfc97337b9b5eb968cac38p0L,
	  0x1.ed291b7225a944efd5bb5524b927p-88L },
	{ 0x1.e264614f5a128a12761fa0p0L,
	  0x1.7ada6467e77f73bf65e04c95e29dp-88L },
	{ 0x1.e502ee78b3ff6273d13014p0L,
	  0x1.3991e8f49659e1693be17ae1d2f9p-88L },
	{ 0x1.e7a51fbc74c834b548b282p0L,
	  0x1.23786758a84f4956354634a416cep-88L },
	{ 0x1.ea4afa2a490d9858f73a18p0L,
	  0xf.5db301f86dea20610ceee13eb7b8p-92L },
	{ 0x1.ecf482d8e67f08db0312fap0L,
	  0x1.949cef462010bb4bc4ce72a900dfp-88L },
	{ 0x1.efa1bee615a27771fd21a8p0L,
	  0x1.2dac1f6dd5d229ff68e46f27e3dfp-88L },
	{ 0x1.f252b376bba974e8696fc2p0L,
	  0x1.6390d4c6ad5476b5162f40e1d9a9p-88L },
	{ 0x1.f50765b6e4540674f84b76p0L,
	  0x2.862baff99000dfc4352ba29b8908p-92L },
	{ 0x1.f7bfdad9cbe138913b4bfep0L,
	  0x7.2bd95c5ce7280fa4d2344a3f5618p-92L },
	{ 0x1.fa7c1819e90d82e90a7e74p0L,
	  0xb.263c1dc060c36f7650b4c0f233a8p-92L },
	{ 0x1.fd3c22b8f71f10975ba4b2p0L,
	  0x1.2bcf3a5e12d269d8ad7c1a4a8875p-88L }
};

/* XXX Prevent compilers from erroneously constant folding these: */
static const volatile long double
huge = 0x1p10000L,
tiny = 0x1p-10000L;

static const long double
twom10000 = 0x1p-10000L;

static const long double
/* log(2**16384 - 0.5) rounded towards zero: */
/* log(2**16384 - 0.5 + 1) rounded towards zero for expm1l() is the same: */
o_threshold = 11356.523406294143949491931077970763428L,
/* log(2**(-16381-64-1)) rounded towards zero: */
u_threshold = -11433.462743336297878837243843452621503L;

/*
 * Our T1 and T2 are chosen to be approximately the points where method
 * A and method B have the same accuracy.  Tang's T1 and T2 are the
 * points where method A's accuracy changes by a full bit.  For Tang,
 * this drop in accuracy makes method A immediately less accurate than
 * method B, but our larger INTERVALS makes method A 2 bits more
 * accurate so it remains the most accurate method significantly
 * closer to the origin despite losing the full bit in our extended
 * range for it.
 *
 * Split the interval [T1, T2] into two intervals [T1, T3] and [T3, T2].
 * Setting T3 to 0 would require the |x| < 0x1p-113 condition to appear
 * in both subintervals, so set T3 = 2**-5, which places the condition
 * into the [T1, T3] interval.
 *
 * XXX we now do this more to (partially) balance the number of terms
 * in the C and D polys than to avoid checking the condition in both
 * intervals.
 *
 * XXX these micro-optimizations are excessive.
 */
static const double
T1 = -0.1659,				/* ~-30.625/128 * log(2) */
T2 = 0.1659,				/* ~30.625/128 * log(2) */
T3 = 0.03125;

/*
 * Domain [-0.1659, 0.03125], range ~[2.9134e-44, 1.8404e-37]:
 * |(exp(x)-1-x-x**2/2)/x - p(x)| < 2**-122.03
 *
 * XXX none of the long double C or D coeffs except C10 is correctly printed.
 * If you re-print their values in %.35Le format, the result is always
 * different.  For example, the last 2 digits in C3 should be 59, not 67.
 * 67 is apparently from rounding an extra-precision value to 36 decimal
 * places.
 */
static const long double
C3 = 1.66666666666666666666666666666666667e-1L,
C4 = 4.16666666666666666666666666666666645e-2L,
C5 = 8.33333333333333333333333333333371638e-3L,
C6 = 1.38888888888888888888888888891188658e-3L,
C7 = 1.98412698412698412698412697235950394e-4L,
C8 = 2.48015873015873015873015112487849040e-5L,
C9 = 2.75573192239858906525606685484412005e-6L,
C10 = 2.75573192239858906612966093057020362e-7L,
C11 = 2.50521083854417203619031960151253944e-8L,
C12 = 2.08767569878679576457272282566520649e-9L,
C13 = 1.60590438367252471783548748824255707e-10L;

/*
 * XXX this has 1 more coeff than needed.
 * XXX can start the double coeffs but not the double mults at C10.
 * With my coeffs (C10-C17 double; s = best_s):
 * Domain [-0.1659, 0.03125], range ~[-1.1976e-37, 1.1976e-37]:
 * |(exp(x)-1-x-x**2/2)/x - p(x)| ~< 2**-122.65
 */
static const double
C14 = 1.1470745580491932e-11,		/*  0x1.93974a81dae30p-37 */
C15 = 7.6471620181090468e-13,		/*  0x1.ae7f3820adab1p-41 */
C16 = 4.7793721460260450e-14,		/*  0x1.ae7cd18a18eacp-45 */
C17 = 2.8074757356658877e-15,		/*  0x1.949992a1937d9p-49 */
C18 = 1.4760610323699476e-16;		/*  0x1.545b43aabfbcdp-53 */

/*
 * Domain [0.03125, 0.1659], range ~[-2.7676e-37, -1.0367e-38]:
 * |(exp(x)-1-x-x**2/2)/x - p(x)| < 2**-121.44
 */
static const long double
D3 = 1.66666666666666666666666666666682245e-1L,
D4 = 4.16666666666666666666666666634228324e-2L,
D5 = 8.33333333333333333333333364022244481e-3L,
D6 = 1.38888888888888888888887138722762072e-3L,
D7 = 1.98412698412698412699085805424661471e-4L,
D8 = 2.48015873015873015687993712101479612e-5L,
D9 = 2.75573192239858944101036288338208042e-6L,
D10 = 2.75573192239853161148064676533754048e-7L,
D11 = 2.50521083855084570046480450935267433e-8L,
D12 = 2.08767569819738524488686318024854942e-9L,
D13 = 1.60590442297008495301927448122499313e-10L;

/*
 * XXX this has 1 more coeff than needed.
 * XXX can start the double coeffs but not the double mults at D11.
 * With my coeffs (D11-D16 double):
 * Domain [0.03125, 0.1659], range ~[-1.1980e-37, 1.1980e-37]:
 * |(exp(x)-1-x-x**2/2)/x - p(x)| ~< 2**-122.65
 */
static const double
D14 = 1.1470726176204336e-11,		/*  0x1.93971dc395d9ep-37 */
D15 = 7.6478532249581686e-13,		/*  0x1.ae892e3D16fcep-41 */
D16 = 4.7628892832607741e-14,		/*  0x1.ad00Dfe41feccp-45 */
D17 = 3.0524857220358650e-15;		/*  0x1.D7e8d886Df921p-49 */

/**
 * @funcname __k_expl
 *
 * @description
 * Computes the exponential of x as 2 raised to the power k times the sum hi +
 * lo, for the long double of arm64 (binary128, whose leading bit is implicit),
 * the kernel of expl(), __k_hexpl() and __hexpl() (FreeBSD: for a finite x that
 * is neither tiny nor huge): x is reduced to k*ln2 + i*ln2/128 + r, with fn =
 * x*INV_L rounded to an integer in double (by adding and taking
 * DBL_RNINT_SHIFT), n = 128*k + i, and ln2/128 as the sum L1 + L2 so that fn*L1
 * is exact; e^r - 1 is a polynomial of degree 10 (an error below 2 raised to
 * the power -124.9, FreeBSD notes), and e^x/2^k = tbl[i]*e^r, as hi = tbl[i].hi
 * and lo the rest.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @row{hip, long double *, [out] Where the upper part of the result goes.}
 * @row{lop, long double *, [out] Where the rest of the result goes.}
 * @row{kp, int *, [out] Where the power of 2 goes.}
 * @endtable
 *
 * @globals
 * @table
 * @row{INV_L, const double, 128 divided by the natural logarithm of 2}
 * @row{L2, const double, The rest of the natural logarithm of 2 divided by 128}
 * @row{L1, const long double, The natural logarithm of 2 divided by 128: its
 *   upper part, with its last bits 0}
 * @row{A2, const long double, The coefficient of x raised to the power 2, 0.5}
 * @row{A3, const long double, The coefficient of x raised to the power 3}
 * @row{A4, const long double, The coefficient of x raised to the power 4}
 * @row{A5, const long double, The coefficient of x raised to the power 5}
 * @row{A6, const long double, The coefficient of x raised to the power 6}
 * @row{A7, const double, The coefficient of x raised to the power 7}
 * @row{A8, const double, The coefficient of x raised to the power 8}
 * @row{A9, const double, The coefficient of x raised to the power 9}
 * @row{A10, const double, The coefficient of x raised to the power 10}
 * @row{tbl, const ldbl_expl_tbl_t[], 2 raised to the power i/128, for i from 0
 *   to 127, each as the sum of its upper bits and the rest}
 * @endtable
 *
 * @locals
 * @table
 * @row{q, long double, The value of the polynomial, minus @p r1}
 * @row{r, long double, The rest of the reduction}
 * @row{r1, long double, The rest of the reduction by the upper part}
 * @row{t, long double, The entry of the table, as one long double}
 * @row{dr, double, @p r rounded to a double, for the terms of double
 *   coefficients}
 * @row{fn, double, The multiple of ln2/128 nearest to @p x, as a double}
 * @row{r2, double, The rest of the reduction by the lower part}
 * @row{n, int, The multiple of ln2/128}
 * @row{n2, int, The index of the entry of the table, @p n modulo 128}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_EXPL_ARM64___K_EXPL_01}: If @p x is in [-11357.216796875,
 *   11357.216796875], @p{__k_expl()} shall store at @p kp an integer k and at
 *   @p hip and @p lop two long doubles whose sum is the exponential of @p x
 *   divided by 2 raised to the power k, in [0.99, 2), within 1 ulp of the exact
 *   value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_001, SRQ_LIBM_HYP_004, SRQ_LIBM_HYP_005,
 *     SRQ_LIBM_HYP_006, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}: @p{__k_expl()} shall, in this
 *   order, set @p fn to @p{(double)x * INV_L + DBL_RNINT_SHIFT -
 *   DBL_RNINT_SHIFT}, set @p n to @p{(int)fn}, set @p n2 to @p{(unsigned)n %
 *   KEXPL_INTERVALS}, store @p{n >> KEXPL_LOG2_INTERVALS} at @p kp, set @p r1
 *   to @p{x - fn * L1}, set @p r2 to @p{fn * -L2}, set @p r to @p{r1 + r2}, set
 *   @p dr to @p r, set @p q to @p{r2 + r * r * (A2 + r * (A3 + r * (A4 + r *
 *   (A5 + r * (A6 + dr * (A7 + dr * (A8 + dr * (A9 + dr * A10))))))))}, set
 *   @p t to @p{tbl[n2].lo + tbl[n2].hi}, store @p{tbl[n2].hi} at @p hip and
 *   store @p{tbl[n2].lo + t * (q + r1)} at @p lop.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 *
 * @design
 * 1. Set @p fn to @p{(double)x * INV_L + DBL_RNINT_SHIFT - DBL_RNINT_SHIFT}.
 *    @llrref{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 * 2. Set @p n to @p{(int)fn}. @llrref{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 * 3. Set @p n2 to @p{(unsigned)n % KEXPL_INTERVALS}.
 *    @llrref{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 * 4. Set @p{*kp} to @p{n >> KEXPL_LOG2_INTERVALS}.
 *    @llrref{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 * 5. Set @p r1 to @p{x - fn * L1}. @llrref{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 * 6. Set @p r2 to @p{fn * -L2}. @llrref{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 * 7. Set @p r to @p{r1 + r2}. @llrref{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 * 8. Set @p dr to @p r. @llrref{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 * 9. Set @p q to @p{r2 + r * r * (A2 + r * (A3 + r * (A4 + r * (A5 + r * (A6 +
 *    dr * (A7 + dr * (A8 + dr * (A9 + dr * A10))))))))}.
 *    @llrref{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 * 10. Set @p t to @p{tbl[n2].lo + tbl[n2].hi}.
 *     @llrref{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 * 11. Set @p{*hip} to @p{tbl[n2].hi}. @llrref{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 * 12. Set @p{*lop} to @p{tbl[n2].lo + t * (q + r1)}.
 *     @llrref{LLRQ_LIBM_EXPL_ARM64___K_EXPL_01}
 *
 * @calls
 * None.
 */
void
__k_expl(long double x, long double *hip, long double *lop, int *kp)
{
	long double q, r, r1, t;
	double dr, fn, r2;
	int n, n2;

	/* Reduce x to (k*ln2 + endpoint[n2] + r1 + r2). */
	fn = (double)x * INV_L + DBL_RNINT_SHIFT - DBL_RNINT_SHIFT;
	n = (int)fn;
	n2 = (unsigned)n % KEXPL_INTERVALS;
	/* Depend on the sign bit being propagated: */
	*kp = n >> KEXPL_LOG2_INTERVALS;
	r1 = x - fn * L1;
	r2 = fn * -L2;
	r = r1 + r2;

	/* Evaluate expl(endpoint[n2] + r1 + r2) = tbl[n2] * expl(r1 + r2). */
	dr = r;
	q = r2 + r * r * (A2 + r * (A3 + r * (A4 + r * (A5 + r * (A6 +
	    dr * (A7 + dr * (A8 + dr * (A9 + dr * A10))))))));
	t = tbl[n2].lo + tbl[n2].hi;
	*hip = tbl[n2].hi;
	*lop = tbl[n2].lo + t * (q + r1);
}


/**
 * @funcname expl
 *
 * @description
 * Computes e raised to the power x (C standard), for the long double of arm64
 * (binary128, whose leading bit is implicit), as the double exp() does: 1 + x
 * when |x| is below 2 raised to the power -114; otherwise e^x/2^k as the sum
 * hi + lo of __k_expl(), times 2 raised to the power k, built from its bits (as
 * 2 raised to the power k + 10000 times 2 raised to the power -10000 for a
 * subnormal result). Beyond o_threshold, huge*huge overflows; below
 * u_threshold, tiny*tiny underflows to 0; -infinity gives +0 and the NaNs and
 * +infinity give x + x.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return e raised to the power x, +infinity on overflow, or a NaN.
 *
 * @globals
 * @table
 * @row{huge, const volatile long double, 2 raised to the power 10000, whose
 *   square overflows}
 * @row{tiny, const volatile long double, 2 raised to the power -10000, whose
 *   square underflows}
 * @row{twom10000, const long double, 2 raised to the power -10000, the scale of
 *   a subnormal result}
 * @row{o_threshold, const long double, 11356.5234062941439488, the natural
 *   logarithm of 2 raised to the power 16384 minus 0.5, rounded toward zero:
 *   beyond it the result overflows}
 * @row{u_threshold, const long double, The natural logarithm of 2 raised to the
 *   power -16446 (x86_64) or -16495 (arm64), rounded toward zero: below it the
 *   result is below half the smallest subnormal number}
 * @endtable
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields}
 * @row{hi, long double, The upper part of e^x/2^k}
 * @row{lo, long double, The rest of e^x/2^k}
 * @row{t, long double, e^x/2^k, as one long double}
 * @row{twopk, long double, 2 raised to the power k (or k + 10000)}
 * @row{k, int, The power of 2 of the result of @p{__k_expl()}}
 * @row{hx, uint16_t, The bits of the sign and the exponent of @p x}
 * @row{ix, uint16_t, The bits of the exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_EXPL_ARM64_EXPL_01}: If @p x is finite and e raised to the
 *   power @p x is not greater than the largest finite long double, @p expl()
 *   shall return e raised to the power @p x, within 2 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_EXPL_ARM64_EXPL_01, LLRQ_LIBM_EXPL_ARM64_EXPL_05,
 *     LLRQ_LIBM_EXPL_ARM64_EXPL_06, LLRQ_LIBM_EXPL_ARM64_EXPL_07,
 *     LLRQ_LIBM_EXPL_ARM64_EXPL_08, LLRQ_LIBM_EXPL_ARM64_EXPL_09,
 *     LLRQ_LIBM_EXPL_ARM64_EXPL_10}
 * - @hlrid{HLRQ_LIBM_EXPL_ARM64_EXPL_02}: If @p x is +0 or -0, @p expl() shall
 *   return 1.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_EXPL_ARM64_EXPL_01, LLRQ_LIBM_EXPL_ARM64_EXPL_06}
 * - @hlrid{HLRQ_LIBM_EXPL_ARM64_EXPL_03}: If @p x is +infinity, @p expl() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_EXPL_ARM64_EXPL_01, LLRQ_LIBM_EXPL_ARM64_EXPL_03}
 * - @hlrid{HLRQ_LIBM_EXPL_ARM64_EXPL_04}: If @p x is -infinity, @p expl() shall
 *   return +0.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_EXPL_ARM64_EXPL_01, LLRQ_LIBM_EXPL_ARM64_EXPL_02}
 * - @hlrid{HLRQ_LIBM_EXPL_ARM64_EXPL_05}: If @p x is a NaN, @p expl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_EXPL_ARM64_EXPL_01, LLRQ_LIBM_EXPL_ARM64_EXPL_02,
 *     LLRQ_LIBM_EXPL_ARM64_EXPL_03}
 * - @hlrid{HLRQ_LIBM_EXPL_ARM64_EXPL_06}: If @p x is finite and e raised to the
 *   power @p x is greater than the largest finite long double, @p expl() shall
 *   return @p{HUGE_VALL} and raise @p{FE_OVERFLOW}, when the rounding direction
 *   is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_EXPL_ARM64_EXPL_01, LLRQ_LIBM_EXPL_ARM64_EXPL_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPL_01}: @p expl() shall set @p{u.e} to @p x,
 *   @p hx to @p{u.xbits.expsign} and @p ix to @p{hx & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPL_01, HLRQ_LIBM_EXPL_ARM64_EXPL_02,
 *     HLRQ_LIBM_EXPL_ARM64_EXPL_03, HLRQ_LIBM_EXPL_ARM64_EXPL_04,
 *     HLRQ_LIBM_EXPL_ARM64_EXPL_05, HLRQ_LIBM_EXPL_ARM64_EXPL_06}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPL_02}: If @p ix is at least
 *   @p{LDBL_EXP_BIAS + 13}, @p ix is @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} (@p x is
 *   an infinity or a NaN) and @p{hx & 0x8000} is not 0, @p expl() shall return
 *   @p{-1 / x}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPL_04, HLRQ_LIBM_EXPL_ARM64_EXPL_05}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPL_03}: If @p ix is at least
 *   @p{LDBL_EXP_BIAS + 13}, @p ix is @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} and @p{hx
 *   & 0x8000} is 0, @p expl() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPL_03, HLRQ_LIBM_EXPL_ARM64_EXPL_05}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPL_04}: If @p ix is at least
 *   @p{LDBL_EXP_BIAS + 13}, @p ix is not @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} and
 *   @p x is greater than @p{o_threshold}, @p expl() shall return @p{huge *
 *   huge}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPL_06}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPL_05}: If @p ix is at least
 *   @p{LDBL_EXP_BIAS + 13}, @p ix is not @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} and
 *   @p x is not greater than @p{o_threshold} and less than @p{u_threshold},
 *   @p expl() shall return @p{tiny * tiny}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPL_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPL_06}: If @p ix is less than
 *   @p{LDBL_EXP_BIAS - 114}, @p expl() shall return @p{1 + x}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPL_01, HLRQ_LIBM_EXPL_ARM64_EXPL_02}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPL_07}: If either @p ix is less than
 *   @p{LDBL_EXP_BIAS + 13} and not less than @p{LDBL_EXP_BIAS - 114}, or @p ix
 *   is at least @p{LDBL_EXP_BIAS + 13}, @p ix is not @p{LDBL_EXP_BIAS +
 *   LDBL_MAX_EXP} and @p x is not greater than @p{o_threshold} and not less
 *   than @p{u_threshold}, @p expl() shall set @p twopk to 1, call
 *   @p{__k_expl()} once with @p x, @p{&hi}, @p{&lo} and @p{&k}, and set @p t to
 *   @p{hi + lo}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPL_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPL_08}: If either @p ix is less than
 *   @p{LDBL_EXP_BIAS + 13} and not less than @p{LDBL_EXP_BIAS - 114}, or @p ix
 *   is at least @p{LDBL_EXP_BIAS + 13}, @p ix is not @p{LDBL_EXP_BIAS +
 *   LDBL_MAX_EXP} and @p x is not greater than @p{o_threshold} and not less
 *   than @p{u_threshold}, and @p k is @p{LDBL_MAX_EXP}, @p expl() shall then
 *   return @p{t * 2 * 0x1p16383L}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPL_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPL_09}: If either @p ix is less than
 *   @p{LDBL_EXP_BIAS + 13} and not less than @p{LDBL_EXP_BIAS - 114}, or @p ix
 *   is at least @p{LDBL_EXP_BIAS + 13}, @p ix is not @p{LDBL_EXP_BIAS +
 *   LDBL_MAX_EXP} and @p x is not greater than @p{o_threshold} and not less
 *   than @p{u_threshold}, and @p k is at least @p{LDBL_MIN_EXP} and not
 *   @p{LDBL_MAX_EXP}, @p expl() shall then set the bits of the sign and the
 *   exponent of @p twopk to @p{LDBL_EXP_BIAS + k} with @p{SET_LDBL_EXPSIGN()}
 *   and return @p{t * twopk}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPL_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPL_10}: If either @p ix is less than
 *   @p{LDBL_EXP_BIAS + 13} and not less than @p{LDBL_EXP_BIAS - 114}, or @p ix
 *   is at least @p{LDBL_EXP_BIAS + 13}, @p ix is not @p{LDBL_EXP_BIAS +
 *   LDBL_MAX_EXP} and @p x is not greater than @p{o_threshold} and not less
 *   than @p{u_threshold}, and @p k is less than @p{LDBL_MIN_EXP}, @p expl()
 *   shall then set the bits of the sign and the exponent of @p twopk to
 *   @p{LDBL_EXP_BIAS + k + 10000} with @p{SET_LDBL_EXPSIGN()} and return @p{t *
 *   twopk * twom10000}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPL_01}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_01}
 * 2. Set @p hx to @p{u.xbits.expsign}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_01}
 * 3. Set @p ix to @p{hx & 0x7fff}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_01}
 * 4. If @p ix is greater than or equal to @p{LDBL_EXP_BIAS + 13}:
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_02},
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_03},
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_04},
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_05}
 *    1. If @p ix is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP}:
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_02},
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_03}
 *       1. If @p{hx & 0x8000} is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_02}
 *          1. Return @p{-1 / x}.
 *       2. Return @p{x + x}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_03}
 *    2. If @p x is greater than @p{o_threshold}:
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_04}
 *       1. Return @p{huge * huge}.
 *    3. If @p x is less than @p{u_threshold}:
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_05}
 *       1. Return @p{tiny * tiny}.
 * 5. Otherwise, if @p ix is less than @p{LDBL_EXP_BIAS - 114}:
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_06}
 *    1. Return @p{1 + x}.
 * 6. Set @p twopk to @p 1. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_07}
 * 7. Call @p{__k_expl()} with the arguments @p x, @p{&hi}, @p{&lo} and @p{&k}.
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_07}
 * 8. Set @p t to @p{hi + lo}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_07}
 * 9. If @p k is greater than or equal to @p{LDBL_MIN_EXP}:
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_08},
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_09}
 *    1. If @p k is equal to @p{LDBL_MAX_EXP}:
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_08}
 *       1. Return @p{t * 2 * 0x1p16383L}.
 *    2. Use the macro @p SET_LDBL_EXPSIGN() with the arguments @p twopk and
 *       @p{LDBL_EXP_BIAS + k}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_09}
 *    3. Return @p{t * twopk}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_09}
 * 10. Otherwise: @llrref{LLRQ_LIBM_EXPL_ARM64_EXPL_10}
 *     1. Use the macro @p SET_LDBL_EXPSIGN() with the arguments @p twopk and
 *        @p{LDBL_EXP_BIAS + k + 10000}.
 *     2. Return @p{t * twopk * twom10000}.
 *
 * @calls
 * - `__k_expl()`
 */
long double
expl(long double x)
{
	ieee_l2bits_t u;
	long double hi, lo, t, twopk;
	int k;
	uint16_t hx, ix;

	/* Filter out exceptional cases. */
	u.e = x;
	hx = u.xbits.expsign;
	ix = hx & 0x7fff;
	if (ix >= LDBL_EXP_BIAS + 13) {		/* |x| >= 8192 or x is NaN */
		if (ix == LDBL_EXP_BIAS + LDBL_MAX_EXP) {
			if (hx & 0x8000) {  /* x is -Inf or -NaN */
				return (-1 / x);
			}
			return (x + x);	/* x is +Inf or +NaN */
		}
		if (x > o_threshold) {
			return (huge * huge);
		}
		if (x < u_threshold) {
			return (tiny * tiny);
		}
	} else if (ix < LDBL_EXP_BIAS - 114) {	/* |x| < 0x1p-114 */
		return (1 + x);		/* 1 with inexact iff x != 0 */
	}

	twopk = 1;
	__k_expl(x, &hi, &lo, &k);
	t = hi + lo;

	/* Scale by 2**k. */
	if (k >= LDBL_MIN_EXP) {
		if (k == LDBL_MAX_EXP) {
			return (t * 2 * 0x1p16383L);
		}
		SET_LDBL_EXPSIGN(twopk, LDBL_EXP_BIAS + k);
		return (t * twopk);
	} else {
		SET_LDBL_EXPSIGN(twopk, LDBL_EXP_BIAS + k + 10000);
		return (t * twopk * twom10000);
	}
}


/**
 * @funcname expm1l
 *
 * @description
 * Computes e raised to the power x, minus 1 (C standard), for the long double
 * of arm64 (binary128, whose leading bit is implicit), as Tang's table-driven
 * method (PTP Tang, Table-driven implementation of the Expm1 function in IEEE
 * floating-point arithmetic, ACM Trans. Math. Soft., 18, 211-222, 1992) as
 * FreeBSD writes it: on (T1, T2), x itself when it is tiny, else x + x*x/2 +
 * x^3*p(x), with one polynomial on (T1, T3) and another on [T3, T2], of degree
 * 18 and 17 (errors below 2 raised to the power -122.03 and -121.44, FreeBSD
 * notes), with x*x/2 split in two parts for accuracy; otherwise, as in
 * __k_expl(), x is reduced to k*ln2 + i*ln2/128 + r and e^x - 1 is
 * 2^k*(tbl[i]*e^r - 2^-k), the 1 taken from the table entry or its tail, as k
 * makes it exact. Beyond o_threshold, huge*huge overflows; from -64 on (ld80)
 * or -128 (ld128) down, tiny - 1 gives -1; -infinity gives -1 and the NaNs and
 * +infinity give x + x.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return e raised to the power x, minus 1, +infinity on overflow, or a NaN.
 *
 * @globals
 * @table
 * @row{huge, const volatile long double, 2 raised to the power 10000, whose
 *   square overflows}
 * @row{tiny, const volatile long double, 2 raised to the power -10000, whose
 *   square underflows}
 * @row{o_threshold, const long double, 11356.5234062941439488, the natural
 *   logarithm of 2 raised to the power 16384 minus 0.5, rounded toward zero:
 *   beyond it the result overflows}
 * @row{T1, const double, -0.1659, about -30.625/128 times the natural logarithm
 *   of 2: the lower end of the polynomials}
 * @row{T2, const double, 0.1659: the upper end of the polynomials}
 * @row{T3, const double, 0.03125: where the polynomial of the C coefficients
 *   ends and that of the D coefficients begins}
 * @row{C3, const long double, The coefficient of x raised to the power 3}
 * @row{C4, const long double, The coefficient of x raised to the power 4}
 * @row{C5, const long double, The coefficient of x raised to the power 5}
 * @row{C6, const long double, The coefficient of x raised to the power 6}
 * @row{C7, const long double, The coefficient of x raised to the power 7}
 * @row{C8, const long double, The coefficient of x raised to the power 8}
 * @row{C9, const long double, The coefficient of x raised to the power 9}
 * @row{C10, const long double, The coefficient of x raised to the power 10}
 * @row{C11, const long double, The coefficient of x raised to the power 11}
 * @row{C12, const long double, The coefficient of x raised to the power 12}
 * @row{C13, const long double, The coefficient of x raised to the power 13}
 * @row{C14, const double, The coefficient of x raised to the power 14}
 * @row{C15, const double, The coefficient of x raised to the power 15}
 * @row{C16, const double, The coefficient of x raised to the power 16}
 * @row{C17, const double, The coefficient of x raised to the power 17}
 * @row{C18, const double, The coefficient of x raised to the power 18}
 * @row{D3, const long double, The coefficient of x raised to the power 3}
 * @row{D4, const long double, The coefficient of x raised to the power 4}
 * @row{D5, const long double, The coefficient of x raised to the power 5}
 * @row{D6, const long double, The coefficient of x raised to the power 6}
 * @row{D7, const long double, The coefficient of x raised to the power 7}
 * @row{D8, const long double, The coefficient of x raised to the power 8}
 * @row{D9, const long double, The coefficient of x raised to the power 9}
 * @row{D10, const long double, The coefficient of x raised to the power 10}
 * @row{D11, const long double, The coefficient of x raised to the power 11}
 * @row{D12, const long double, The coefficient of x raised to the power 12}
 * @row{D13, const long double, The coefficient of x raised to the power 13}
 * @row{D14, const double, The coefficient of x raised to the power 14}
 * @row{D15, const double, The coefficient of x raised to the power 15}
 * @row{D16, const double, The coefficient of x raised to the power 16}
 * @row{D17, const double, The coefficient of x raised to the power 17}
 * @row{INV_L, const double, 128 divided by the natural logarithm of 2}
 * @row{L2, const double, The rest of the natural logarithm of 2 divided by 128}
 * @row{L1, const long double, The natural logarithm of 2 divided by 128: its
 *   upper part, with its last bits 0}
 * @row{A2, const long double, The coefficient of x raised to the power 2 of
 *   e^r, 0.5}
 * @row{A3, const long double, The coefficient of x raised to the power 3}
 * @row{A4, const long double, The coefficient of x raised to the power 4}
 * @row{A5, const long double, The coefficient of x raised to the power 5}
 * @row{A6, const long double, The coefficient of x raised to the power 6}
 * @row{A7, const double, The coefficient of x raised to the power 7}
 * @row{A8, const double, The coefficient of x raised to the power 8}
 * @row{A9, const double, The coefficient of x raised to the power 9}
 * @row{A10, const double, The coefficient of x raised to the power 10}
 * @row{tbl, const ldbl_expl_tbl_t[], 2 raised to the power i/128, for i from 0
 *   to 127, each as the sum of its upper bits and the rest}
 * @endtable
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields}
 * @row{v, ieee_l2bits_t, 2 raised to the power k, then to the power -k}
 * @row{hx2_hi, long double, Half the square of @p{x_hi}}
 * @row{hx2_lo, long double, The rest of half the square of @p x}
 * @row{q, long double, The terms of the polynomial from x raised to the power
 *   3, or of e^r - 1 from the power 2}
 * @row{r, long double, The rest of the reduction}
 * @row{r1, long double, The rest of the reduction by the upper part}
 * @row{t, long double, The entry of the table, then the result before its
 *   scaling}
 * @row{twomk, long double, 2 raised to the power -k}
 * @row{twopk, long double, 2 raised to the power k}
 * @row{x_hi, long double, @p x rounded to a float}
 * @row{x_lo, long double, The rest of @p x}
 * @row{x2, long double, The square of @p x}
 * @row{dr, double, @p r rounded to a double}
 * @row{dx, double, @p x rounded to a double}
 * @row{fn, double, The multiple of ln2/128 nearest to @p x}
 * @row{r2, double, The rest of the reduction by the lower part}
 * @row{k, int, The power of 2 of the result}
 * @row{n, int, The multiple of ln2/128}
 * @row{n2, int, The index of the entry of the table}
 * @row{hx, uint16_t, The bits of the sign and the exponent of @p x}
 * @row{ix, uint16_t, The bits of the exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}: If @p x is finite and e raised to
 *   the power @p x, minus 1, is not greater than the largest finite long
 *   double, @p expm1l() shall return e raised to the power @p x, minus 1,
 *   within 2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_EXPL_ARM64_EXPM1L_01, LLRQ_LIBM_EXPL_ARM64_EXPM1L_05,
 *     LLRQ_LIBM_EXPL_ARM64_EXPM1L_07, LLRQ_LIBM_EXPL_ARM64_EXPM1L_08,
 *     LLRQ_LIBM_EXPL_ARM64_EXPM1L_09, LLRQ_LIBM_EXPL_ARM64_EXPM1L_10,
 *     LLRQ_LIBM_EXPL_ARM64_EXPM1L_11, LLRQ_LIBM_EXPL_ARM64_EXPM1L_12,
 *     LLRQ_LIBM_EXPL_ARM64_EXPM1L_13, LLRQ_LIBM_EXPL_ARM64_EXPM1L_14,
 *     LLRQ_LIBM_EXPL_ARM64_EXPM1L_15, LLRQ_LIBM_EXPL_ARM64_EXPM1L_16,
 *     LLRQ_LIBM_EXPL_ARM64_EXPM1L_17, LLRQ_LIBM_EXPL_ARM64_EXPM1L_18}
 * - @hlrid{HLRQ_LIBM_EXPL_ARM64_EXPM1L_02}: If @p x is +0 or -0, @p expm1l()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_EXP_003}
 *   @traces_to{LLRQ_LIBM_EXPL_ARM64_EXPM1L_01, LLRQ_LIBM_EXPL_ARM64_EXPM1L_06}
 * - @hlrid{HLRQ_LIBM_EXPL_ARM64_EXPM1L_03}: If @p x is +infinity, @p expm1l()
 *   shall return +infinity.
 *   @traced_from{SRQ_LIBM_EXP_003}
 *   @traces_to{LLRQ_LIBM_EXPL_ARM64_EXPM1L_01, LLRQ_LIBM_EXPL_ARM64_EXPM1L_03}
 * - @hlrid{HLRQ_LIBM_EXPL_ARM64_EXPM1L_04}: If @p x is -infinity, @p expm1l()
 *   shall return -1.
 *   @traced_from{SRQ_LIBM_EXP_003}
 *   @traces_to{LLRQ_LIBM_EXPL_ARM64_EXPM1L_01, LLRQ_LIBM_EXPL_ARM64_EXPM1L_02}
 * - @hlrid{HLRQ_LIBM_EXPL_ARM64_EXPM1L_05}: If @p x is a NaN, @p expm1l() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_EXP_003}
 *   @traces_to{LLRQ_LIBM_EXPL_ARM64_EXPM1L_01, LLRQ_LIBM_EXPL_ARM64_EXPM1L_02,
 *     LLRQ_LIBM_EXPL_ARM64_EXPM1L_03}
 * - @hlrid{HLRQ_LIBM_EXPL_ARM64_EXPM1L_06}: If @p x is finite and e raised to
 *   the power @p x is greater than the largest finite long double, @p expm1l()
 *   shall return @p{HUGE_VALL} and raise @p{FE_OVERFLOW}, when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_003}
 *   @traces_to{LLRQ_LIBM_EXPL_ARM64_EXPM1L_01, LLRQ_LIBM_EXPL_ARM64_EXPM1L_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_01}: @p expm1l() shall set @p{u.e} to
 *   @p x, @p hx to @p{u.xbits.expsign} and @p ix to @p{hx & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01,
 *     HLRQ_LIBM_EXPL_ARM64_EXPM1L_02, HLRQ_LIBM_EXPL_ARM64_EXPM1L_03,
 *     HLRQ_LIBM_EXPL_ARM64_EXPM1L_04, HLRQ_LIBM_EXPL_ARM64_EXPM1L_05,
 *     HLRQ_LIBM_EXPL_ARM64_EXPM1L_06}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_02}: If @p ix is at least
 *   @p{LDBL_EXP_BIAS + 7}, @p ix is @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} (@p x is
 *   an infinity or a NaN) and @p{hx & 0x8000} is not 0, @p expm1l() shall
 *   return @p{-1 / x - 1}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_04,
 *     HLRQ_LIBM_EXPL_ARM64_EXPM1L_05}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_03}: If @p ix is at least
 *   @p{LDBL_EXP_BIAS + 7}, @p ix is @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} and @p{hx
 *   & 0x8000} is 0, @p expm1l() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_03,
 *     HLRQ_LIBM_EXPL_ARM64_EXPM1L_05}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_04}: If @p ix is at least
 *   @p{LDBL_EXP_BIAS + 7}, @p ix is not @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} and
 *   @p x is greater than @p{o_threshold}, @p expm1l() shall return @p{huge *
 *   huge}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_06}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_05}: If @p ix is at least
 *   @p{LDBL_EXP_BIAS + 7}, @p ix is not @p{LDBL_EXP_BIAS + LDBL_MAX_EXP}, @p x
 *   is not greater than @p{o_threshold} and @p{hx & 0x8000} is not 0,
 *   @p expm1l() shall return @p{tiny - 1}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_06}: If @p x is greater than @p{T1} and
 *   less than @p{T2}, @p ix is less than @p{LDBL_EXP_BIAS - 113} and @p x is
 *   equal to 0, @p expm1l() shall return @p x.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_02}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_07}: If @p x is greater than @p{T1} and
 *   less than @p{T2}, @p ix is less than @p{LDBL_EXP_BIAS - 113} and @p x is
 *   not equal to 0, @p expm1l() shall return @p{(0x1p200 * x + fabsl(x)) *
 *   0x1p-200}, calling @p fabsl() once with @p x.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_08}: If @p x is greater than @p{T1} and
 *   less than @p{T2}, @p x is less than @p{T3} and @p ix is not less than
 *   @p{LDBL_EXP_BIAS - 113}, @p expm1l() shall set @p x2 to @p{x * x}, @p dx to
 *   @p x (rounded to a double), @p q to @p{x * x2 * C3 + x2 * x2 * (C4 + x *
 *   (C5 + x * (C6 + x * (C7 + x * (C8 + x * (C9 + x * (C10 + x * (C11 + x *
 *   (C12 + x * (C13 + dx * (C14 + dx * (C15 + dx * (C16 + dx * (C17 + dx *
 *   C18))))))))))))))} and set @p x_hi to @p{(float)x}, set @p x_lo to @p{x -
 *   x_hi}, set @p hx2_hi to @p{x_hi * x_hi / 2} and set @p hx2_lo to @p{x_lo *
 *   (x + x_hi) / 2}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_09}: If @p x is greater than @p{T1} and
 *   less than @p{T2} and @p ix is at least @p{LDBL_EXP_BIAS - 7}, @p expm1l()
 *   shall then return @p{(hx2_hi + x_hi) + (hx2_lo + x_lo + q)}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_10}: If @p x is greater than @p{T1} and
 *   less than @p{T2} and @p ix is not less than @p{LDBL_EXP_BIAS - 113} and
 *   less than @p{LDBL_EXP_BIAS - 7}, @p expm1l() shall then return @p{x +
 *   (hx2_lo + q + hx2_hi)}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}: If @p x is finite, not in (@p{T1},
 *   @p{T2}), not greater than @p{o_threshold} and not a negative number whose
 *   @p ix is at least @p{LDBL_EXP_BIAS + 7}, @p expm1l() shall set @p fn to
 *   @p{(double)x * INV_L + DBL_RNINT_SHIFT - DBL_RNINT_SHIFT}, set @p n to
 *   @p{(int)fn}, set @p n2 to @p{(unsigned)n % KEXPL_INTERVALS}, set @p k to
 *   @p{n >> KEXPL_LOG2_INTERVALS}, set @p r1 to @p{x - fn * L1}, set @p r2 to
 *   @p{fn * -L2}, set @p r to @p{r1 + r2}, set @p{v.e} to @p{1}, set
 *   @p{v.xbits.expsign} to @p{LDBL_EXP_BIAS + k}, set @p twopk to @p{v.e}, set
 *   @p dr to @p r, set @p q to @p{r2 + r * r * (A2 + r * (A3 + r * (A4 + r *
 *   (A5 + r * (A6 + dr * (A7 + dr * (A8 + dr * (A9 + dr * A10))))))))} and set
 *   @p t to @p{tbl[n2].lo + tbl[n2].hi}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_12}: If @p x is finite, not in (@p{T1},
 *   @p{T2}), not greater than @p{o_threshold} and not a negative number whose
 *   @p ix is at least @p{LDBL_EXP_BIAS + 7} and @p k is 0, @p expm1l() shall
 *   then set @p t to @p{(tbl[n2].hi - 1) + (tbl[n2].lo * (r1 + 1) + t * q +
 *   tbl[n2].hi * r1)} and return @p t.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_13}: If @p x is finite, not in (@p{T1},
 *   @p{T2}), not greater than @p{o_threshold} and not a negative number whose
 *   @p ix is at least @p{LDBL_EXP_BIAS + 7} and @p k is -1, @p expm1l() shall
 *   then set @p t to @p{(tbl[n2].hi - 2) + (tbl[n2].lo * (r1 + 1) + t * q +
 *   tbl[n2].hi * r1)} and return @p{t / 2}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_14}: If @p x is finite, not in (@p{T1},
 *   @p{T2}), not greater than @p{o_threshold} and not a negative number whose
 *   @p ix is at least @p{LDBL_EXP_BIAS + 7} and @p k is less than -7,
 *   @p expm1l() shall then set @p t to @p{tbl[n2].hi + (tbl[n2].lo + t * (q +
 *   r1))} and return @p{t * twopk - 1}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_15}: If @p x is finite, not in (@p{T1},
 *   @p{T2}), not greater than @p{o_threshold} and not a negative number whose
 *   @p ix is at least @p{LDBL_EXP_BIAS + 7} and @p k is greater than @p{2 *
 *   LDBL_MANT_DIG - 1}, @p expm1l() shall then set @p t to @p{tbl[n2].hi +
 *   (tbl[n2].lo + t * (q + r1))} and return @p{t * 2 * 0x1p16383L - 1} if @p k
 *   is @p{LDBL_MAX_EXP} and @p{t * twopk - 1} if it is not.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_16}: If @p x is greater than @p{T1} and
 *   less than @p{T2} and @p x is not less than @p{T3}, @p expm1l() shall set
 *   @p x2 to @p{x * x}, @p dx to @p x (rounded to a double), @p q to @p{x *
 *   x2 * D3 + x2 * x2 * (D4 + x * (D5 + x * (D6 + x * (D7 + x * (D8 + x * (D9 +
 *   x * (D10 + x * (D11 + x * (D12 + x * (D13 + dx * (D14 + dx * (D15 + dx *
 *   (D16 + dx * D17)))))))))))))} and set @p x_hi to @p{(float)x}, set @p x_lo
 *   to @p{x - x_hi}, set @p hx2_hi to @p{x_hi * x_hi / 2} and set @p hx2_lo to
 *   @p{x_lo * (x + x_hi) / 2}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_17}: If @p x is finite, not in (@p{T1},
 *   @p{T2}), not greater than @p{o_threshold} and not a negative number whose
 *   @p ix is at least @p{LDBL_EXP_BIAS + 7}, @p k is at least -7, not 0, not -1
 *   and not greater than @p{LDBL_MANT_DIG - 1}, @p expm1l() shall then set
 *   @p{v.xbits.expsign} to @p{LDBL_EXP_BIAS - k}, @p twomk to @p{v.e} and @p t
 *   to @p{(tbl[n2].hi - twomk) + (tbl[n2].lo + t * (q + r1))}, and return
 *   @p{t * twopk}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * - @llrid{LLRQ_LIBM_EXPL_ARM64_EXPM1L_18}: If @p x is finite, not in (@p{T1},
 *   @p{T2}), not greater than @p{o_threshold} and not a negative number whose
 *   @p ix is at least @p{LDBL_EXP_BIAS + 7} and @p k is greater than
 *   @p{LDBL_MANT_DIG - 1} and not greater than @p{2 * LDBL_MANT_DIG - 1},
 *   @p expm1l() shall then set @p{v.xbits.expsign} to @p{LDBL_EXP_BIAS - k},
 *   @p twomk to @p{v.e} and @p t to @p{tbl[n2].hi + (tbl[n2].lo - twomk + t *
 *   (q + r1))}, and return @p{t * twopk}.
 *   @traced_from{HLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * 2. Set @p hx to @p{u.xbits.expsign}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * 3. Set @p ix to @p{hx & 0x7fff}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_01}
 * 4. If @p ix is greater than or equal to @p{LDBL_EXP_BIAS + 7}:
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_02},
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_03},
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_04},
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_05}
 *    1. If @p ix is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP}:
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_02},
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_03}
 *       1. If @p{hx & 0x8000} is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_02}
 *          1. Return @p{-1 / x - 1}.
 *       2. Return @p{x + x}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_03}
 *    2. If @p x is greater than @p{o_threshold}:
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_04}
 *       1. Return @p{huge * huge}.
 *    3. If @p{hx & 0x8000} is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_05}
 *       1. Return @p{tiny - 1}.
 * 5. If @p{T1} is less than @p x and @p x is less than @p{T2}:
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_06},
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_07},
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_08},
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_09},
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_10},
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_16}
 *    1. Set @p x2 to @p{x * x}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_08},
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_16}
 *    2. Set @p dx to @p x. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_08},
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_16}
 *    3. If @p x is less than @p{T3}: @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_06},
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_07},
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_08}
 *       1. If @p ix is less than @p{LDBL_EXP_BIAS - 113}:
 *          @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_06},
 *          @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_07}
 *          1. If @p x is equal to @p 0: @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_06}
 *             1. Return @p x.
 *          2. Otherwise: @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_07}
 *             1. Call @p fabsl() with the argument @p x, and return
 *                @p{(0x1p200 * x + fabsl(x)) * 0x1p-200}.
 *       2. Set @p q to @p{x * x2 * C3 + x2 * x2 * (C4 + x * (C5 + x * (C6 + x *
 *          (C7 + x * (C8 + x * (C9 + x * (C10 + x * (C11 + x * (C12 + x *
 *          (C13 + dx * (C14 + dx * (C15 + dx * (C16 + dx * (C17 + dx *
 *          C18))))))))))))))}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_08}
 *    4. Otherwise: @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_16}
 *       1. Set @p q to @p{x * x2 * D3 + x2 * x2 * (D4 + x * (D5 + x * (D6 + x *
 *          (D7 + x * (D8 + x * (D9 + x * (D10 + x * (D11 + x * (D12 + x *
 *          (D13 + dx * (D14 + dx * (D15 + dx * (D16 + dx * D17)))))))))))))}.
 *    5. Set @p x_hi to @p{(float)x}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_08},
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_16}
 *    6. Set @p x_lo to @p{x - x_hi}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_08},
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_16}
 *    7. Set @p hx2_hi to @p{x_hi * x_hi / 2}.
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_08},
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_16}
 *    8. Set @p hx2_lo to @p{x_lo * (x + x_hi) / 2}.
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_08},
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_16}
 *    9. If @p ix is greater than or equal to @p{LDBL_EXP_BIAS - 7}:
 *       @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_09}
 *       1. Return @p{(hx2_hi + x_hi) + (hx2_lo + x_lo + q)}.
 *    10. Otherwise: @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_10}
 *        1. Return @p{x + (hx2_lo + q + hx2_hi)}.
 * 6. Set @p fn to @p{(double)x * INV_L + DBL_RNINT_SHIFT - DBL_RNINT_SHIFT}.
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}
 * 7. Set @p n to @p{(int)fn}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}
 * 8. Set @p n2 to @p{(unsigned)n % KEXPL_INTERVALS}.
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}
 * 9. Set @p k to @p{n >> KEXPL_LOG2_INTERVALS}.
 *    @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}
 * 10. Set @p r1 to @p{x - fn * L1}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}
 * 11. Set @p r2 to @p{fn * -L2}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}
 * 12. Set @p r to @p{r1 + r2}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}
 * 13. Set @p{v.e} to @p{1}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}
 * 14. Set @p{v.xbits.expsign} to @p{LDBL_EXP_BIAS + k}.
 *     @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}
 * 15. Set @p twopk to @p{v.e}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}
 * 16. Set @p dr to @p r. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}
 * 17. Set @p q to @p{r2 + r * r * (A2 + r * (A3 + r * (A4 + r * (A5 + r * (A6 +
 *     dr * (A7 + dr * (A8 + dr * (A9 + dr * A10))))))))}.
 *     @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}
 * 18. Set @p t to @p{tbl[n2].lo + tbl[n2].hi}.
 *     @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_11}
 * 19. If @p k is equal to @p 0: @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_12}
 *     1. Set @p t to @p{(tbl[n2].hi - 1) + (tbl[n2].lo * (r1 + 1) + t * q +
 *        tbl[n2].hi * r1)}.
 *     2. Return @p t.
 * 20. If @p k is equal to @p -1: @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_13}
 *     1. Set @p t to @p{(tbl[n2].hi - 2) + (tbl[n2].lo * (r1 + 1) + t * q +
 *        tbl[n2].hi * r1)}.
 *     2. Return @p{t / 2}.
 * 21. If @p k is less than @p -7: @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_14}
 *     1. Set @p t to @p{tbl[n2].hi + (tbl[n2].lo + t * (q + r1))}.
 *     2. Return @p{t * twopk - 1}.
 * 22. If @p k is greater than @p{2 * LDBL_MANT_DIG - 1}:
 *     @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_15}
 *     1. Set @p t to @p{tbl[n2].hi + (tbl[n2].lo + t * (q + r1))}.
 *     2. If @p k is equal to @p{LDBL_MAX_EXP}:
 *        1. Return @p{t * 2 * 0x1p16383L - 1}.
 *     3. Return @p{t * twopk - 1}.
 * 23. Set @p{v.xbits.expsign} to @p{LDBL_EXP_BIAS - k}.
 *     @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_17},
 *     @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_18}
 * 24. Set @p twomk to @p{v.e}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_17},
 *     @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_18}
 * 25. If @p k is greater than @p{LDBL_MANT_DIG - 1}:
 *     @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_18}
 *     1. Set @p t to @p{tbl[n2].hi + (tbl[n2].lo - twomk + t * (q + r1))}.
 * 26. Otherwise: @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_17}
 *     1. Set @p t to @p{(tbl[n2].hi - twomk) + (tbl[n2].lo + t * (q + r1))}.
 * 27. Return @p{t * twopk}. @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_17},
 *     @llrref{LLRQ_LIBM_EXPL_ARM64_EXPM1L_18}
 *
 * @calls
 * - fabsl()
 */
long double
expm1l(long double x)
{
	ieee_l2bits_t u, v;
	long double hx2_hi, hx2_lo, q, r, r1, t, twomk, twopk, x_hi;
	long double x_lo, x2;
	double dr, dx, fn, r2;
	int k, n, n2;
	uint16_t hx, ix;

	/* Filter out exceptional cases. */
	u.e = x;
	hx = u.xbits.expsign;
	ix = hx & 0x7fff;
	if (ix >= LDBL_EXP_BIAS + 7) {		/* |x| >= 128 or x is NaN */
		if (ix == LDBL_EXP_BIAS + LDBL_MAX_EXP) {
			if (hx & 0x8000) {  /* x is -Inf or -NaN */
				return (-1 / x - 1);
			}
			return (x + x);	/* x is +Inf or +NaN */
		}
		if (x > o_threshold) {
			return (huge * huge);
		}
		/*
		 * expm1l() never underflows, but it must avoid
		 * unrepresentable large negative exponents.  We used a
		 * much smaller threshold for large |x| above than in
		 * expl() so as to handle not so large negative exponents
		 * in the same way as large ones here.
		 */
		if (hx & 0x8000) {	/* x <= -128 */
			return (tiny - 1);	/* good for x < -114ln2 - eps */
		}
	}

	if (T1 < x && x < T2) {
		x2 = x * x;
		dx = x;

		if (x < T3) {
			if (ix < LDBL_EXP_BIAS - 113) {	/* |x| < 0x1p-113 */
				/* x (rounded) with inexact if x != 0: */
				if (x == 0) {
					return x;
				} else {
					return (0x1p200 * x + fabsl(x)) *
						0x1p-200;
				}
			}
			q = x * x2 * C3 + x2 * x2 * (C4 + x * (C5 + x * (C6 +
			    x * (C7 + x * (C8 + x * (C9 + x * (C10 +
			    x * (C11 + x * (C12 + x * (C13 +
			    dx * (C14 + dx * (C15 + dx * (C16 +
			    dx * (C17 + dx * C18))))))))))))));
		} else {
			q = x * x2 * D3 + x2 * x2 * (D4 + x * (D5 + x * (D6 +
			    x * (D7 + x * (D8 + x * (D9 + x * (D10 +
			    x * (D11 + x * (D12 + x * (D13 +
			    dx * (D14 + dx * (D15 + dx * (D16 +
			    dx * D17)))))))))))));
		}

		x_hi = (float)x;
		x_lo = x - x_hi;
		hx2_hi = x_hi * x_hi / 2;
		hx2_lo = x_lo * (x + x_hi) / 2;
		if (ix >= LDBL_EXP_BIAS - 7) {
			return ((hx2_hi + x_hi) + (hx2_lo + x_lo + q));
		} else {
			return (x + (hx2_lo + q + hx2_hi));
		}
	}

	/* Reduce x to (k*ln2 + endpoint[n2] + r1 + r2). */
	fn = (double)x * INV_L + DBL_RNINT_SHIFT - DBL_RNINT_SHIFT;
	n = (int)fn;
	n2 = (unsigned)n % KEXPL_INTERVALS;
	k = n >> KEXPL_LOG2_INTERVALS;
	r1 = x - fn * L1;
	r2 = fn * -L2;
	r = r1 + r2;

	/* Prepare scale factor. */
	v.e = 1;
	v.xbits.expsign = LDBL_EXP_BIAS + k;
	twopk = v.e;

	/*
	 * Evaluate lower terms of
	 * expl(endpoint[n2] + r1 + r2) = tbl[n2] * expl(r1 + r2).
	 */
	dr = r;
	q = r2 + r * r * (A2 + r * (A3 + r * (A4 + r * (A5 + r * (A6 +
	    dr * (A7 + dr * (A8 + dr * (A9 + dr * A10))))))));

	t = tbl[n2].lo + tbl[n2].hi;

	if (k == 0) {
		t = (tbl[n2].hi - 1) + (tbl[n2].lo * (r1 + 1) + t * q +
		    tbl[n2].hi * r1);
		return (t);
	}
	if (k == -1) {
		t = (tbl[n2].hi - 2) + (tbl[n2].lo * (r1 + 1) + t * q +
		    tbl[n2].hi * r1);
		return (t / 2);
	}
	if (k < -7) {
		t = tbl[n2].hi + (tbl[n2].lo + t * (q + r1));
		return (t * twopk - 1);
	}
	if (k > 2 * LDBL_MANT_DIG - 1) {
		t = tbl[n2].hi + (tbl[n2].lo + t * (q + r1));
		if (k == LDBL_MAX_EXP) {
			return (t * 2 * 0x1p16383L - 1);
		}
		return (t * twopk - 1);
	}

	v.xbits.expsign = LDBL_EXP_BIAS - k;
	twomk = v.e;

	if (k > LDBL_MANT_DIG - 1) {
		t = tbl[n2].hi + (tbl[n2].lo - twomk + t * (q + r1));
	} else {
		t = (tbl[n2].hi - twomk) + (tbl[n2].lo + t * (q + r1));
	}
	return (t * twopk);
}

