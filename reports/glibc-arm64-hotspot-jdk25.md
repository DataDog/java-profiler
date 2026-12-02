---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-02 06:08:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 9 |
| Allocations | 48 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 8 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 42-64 cores)</summary>

```
1796209461 42
1796209466 42
1796209471 42
1796209476 42
1796209481 42
1796209486 42
1796209491 42
1796209496 42
1796209501 42
1796209506 42
1796209511 42
1796209516 42
1796209521 42
1796209526 42
1796209531 42
1796209536 60
1796209541 60
1796209546 60
1796209551 60
1796209556 64
```
</details>

---

