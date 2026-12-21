---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-21 05:36:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 48 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 8 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 8 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (2 unique values: 48-64 cores)</summary>

```
1797849144 48
1797849149 48
1797849154 48
1797849159 48
1797849164 48
1797849169 48
1797849174 48
1797849179 48
1797849184 48
1797849189 48
1797849194 48
1797849199 48
1797849204 48
1797849209 48
1797849214 48
1797849219 48
1797849224 64
1797849229 64
1797849234 64
1797849239 64
```
</details>

---

