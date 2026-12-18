---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 20:05:36 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 9 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 7 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797555673 30
1797555678 30
1797555683 30
1797555688 30
1797555693 30
1797555698 30
1797555703 30
1797555708 30
1797555713 30
1797555718 30
1797555723 30
1797555728 30
1797555733 30
1797555738 30
1797555743 30
1797555748 30
1797555753 30
1797555758 30
1797555763 30
1797555768 30
```
</details>

---

