---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-02 06:08:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 26 |
| CPU Cores (end) | 22 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 60 |
| Sample Rate | 1.00/sec |
| Health Score | 62% |
| Threads | 10 |
| Allocations | 44 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 6 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 22-26 cores)</summary>

```
1796209397 26
1796209402 26
1796209407 26
1796209412 26
1796209417 26
1796209422 26
1796209427 24
1796209432 24
1796209437 24
1796209442 24
1796209447 22
1796209452 22
1796209457 22
1796209462 22
1796209467 22
1796209472 22
1796209477 22
1796209482 22
1796209487 22
1796209492 22
```
</details>

---

