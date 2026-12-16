---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 18:32:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 34 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 5 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 32-52 cores)</summary>

```
1797463644 34
1797463649 32
1797463654 32
1797463659 52
1797463664 52
1797463669 52
1797463674 52
1797463679 52
1797463684 52
1797463689 52
1797463694 52
1797463699 52
1797463704 52
1797463709 52
1797463714 52
1797463719 52
1797463724 52
1797463729 52
1797463734 52
1797463739 52
```
</details>

---

