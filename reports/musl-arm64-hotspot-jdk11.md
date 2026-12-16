---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 18:32:13 EST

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
| CPU Cores (start) | 51 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 99 |
| Sample Rate | 1.65/sec |
| Health Score | 103% |
| Threads | 8 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 9 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (2 unique values: 51-59 cores)</summary>

```
1797463654 51
1797463659 51
1797463664 51
1797463669 59
1797463674 59
1797463679 59
1797463684 59
1797463689 59
1797463694 59
1797463699 59
1797463704 59
1797463709 59
1797463714 59
1797463719 59
1797463724 59
1797463729 59
1797463734 59
1797463739 59
1797463744 59
1797463749 59
```
</details>

---

