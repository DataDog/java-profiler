---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-05 00:04:25 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 8 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 7 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796446777 64
1796446782 64
1796446787 64
1796446792 64
1796446797 64
1796446802 64
1796446807 64
1796446812 64
1796446817 64
1796446822 64
1796446827 64
1796446832 64
1796446837 64
1796446842 64
1796446847 64
1796446852 64
1796446857 64
1796446862 64
1796446867 64
1796446872 64
```
</details>

---

