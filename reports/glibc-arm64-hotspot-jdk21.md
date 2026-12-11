---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 05:54:11 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 11 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 12 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (2 unique values: 30-64 cores)</summary>

```
1796986225 30
1796986230 30
1796986235 30
1796986240 30
1796986245 30
1796986250 30
1796986255 30
1796986260 30
1796986265 30
1796986270 30
1796986275 30
1796986280 30
1796986285 30
1796986290 30
1796986295 30
1796986300 30
1796986305 30
1796986310 30
1796986315 30
1796986320 30
```
</details>

---

