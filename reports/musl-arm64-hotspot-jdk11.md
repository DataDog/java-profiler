---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 09:31:17 EST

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
| CPU Samples | 102 |
| Sample Rate | 1.70/sec |
| Health Score | 106% |
| Threads | 10 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 11 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796912762 64
1796912767 64
1796912772 64
1796912777 64
1796912782 64
1796912787 64
1796912792 64
1796912797 64
1796912802 64
1796912807 64
1796912812 64
1796912817 64
1796912822 64
1796912827 64
1796912832 64
1796912837 64
1796912842 64
1796912847 64
1796912852 64
1796912857 64
```
</details>

---

