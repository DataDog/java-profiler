---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 05:34:21 EST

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
| CPU Cores (start) | 60 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 79 |
| Sample Rate | 1.32/sec |
| Health Score | 82% |
| Threads | 11 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 11 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 55-64 cores)</summary>

```
1796812223 60
1796812228 60
1796812233 55
1796812238 55
1796812243 55
1796812248 55
1796812253 55
1796812258 55
1796812263 55
1796812268 55
1796812273 55
1796812278 55
1796812283 55
1796812288 55
1796812293 60
1796812298 60
1796812303 60
1796812308 64
1796812313 64
1796812318 64
```
</details>

---

