---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 11:32:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 88 |
| Sample Rate | 1.47/sec |
| Health Score | 92% |
| Threads | 11 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 11 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (2 unique values: 42-47 cores)</summary>

```
1796833532 47
1796833537 42
1796833542 42
1796833547 42
1796833552 42
1796833557 42
1796833562 42
1796833567 42
1796833572 42
1796833577 42
1796833582 42
1796833587 42
1796833592 42
1796833597 42
1796833602 47
1796833607 47
1796833612 47
1796833617 47
1796833622 42
1796833627 42
```
</details>

---

