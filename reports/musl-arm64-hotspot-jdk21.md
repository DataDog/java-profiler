---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-03 12:24:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 35 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 11 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 9 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (5 unique values: 25-62 cores)</summary>

```
1796318357 35
1796318362 35
1796318367 30
1796318372 30
1796318377 30
1796318382 30
1796318387 30
1796318392 25
1796318397 25
1796318402 25
1796318407 25
1796318412 25
1796318417 25
1796318422 25
1796318427 25
1796318432 30
1796318437 30
1796318442 30
1796318447 30
1796318452 57
```
</details>

---

