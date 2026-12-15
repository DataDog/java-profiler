---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 08:16:52 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 72 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 112 |
| Sample Rate | 1.87/sec |
| Health Score | 117% |
| Threads | 7 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 59-91 cores)</summary>

```
1797340215 59
1797340220 59
1797340225 59
1797340230 59
1797340235 59
1797340240 82
1797340245 82
1797340250 82
1797340255 82
1797340260 82
1797340265 82
1797340270 82
1797340275 82
1797340280 82
1797340285 82
1797340290 91
1797340295 91
1797340300 91
1797340305 91
1797340310 91
```
</details>

---

