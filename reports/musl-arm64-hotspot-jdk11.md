---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 12:37:36 EST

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
| CPU Cores (start) | 59 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 9 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 9 |
| Allocations | 30 |

<details>
<summary>CPU Timeline (2 unique values: 51-59 cores)</summary>

```
1797269594 59
1797269599 59
1797269604 59
1797269609 59
1797269614 59
1797269619 51
1797269624 51
1797269629 51
1797269634 51
1797269640 51
1797269645 51
1797269650 51
1797269655 51
1797269660 51
1797269665 51
1797269670 51
1797269675 51
1797269680 51
1797269685 51
1797269690 51
```
</details>

---

