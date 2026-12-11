---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 12:24:52 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 74 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 151 |
| Sample Rate | 2.52/sec |
| Health Score | 158% |
| Threads | 11 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 74-87 cores)</summary>

```
1797009557 74
1797009562 74
1797009567 74
1797009572 74
1797009577 74
1797009582 74
1797009587 79
1797009592 79
1797009597 79
1797009602 79
1797009607 79
1797009612 79
1797009617 79
1797009622 79
1797009627 79
1797009632 79
1797009637 79
1797009642 79
1797009647 79
1797009652 87
```
</details>

---

